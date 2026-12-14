#include <SDL3/SDL.h>
#include "health.hpp"
#include "weather_worker.hpp"
#include "agenda_worker.hpp"
#include "photo_worker.hpp"
#include "motion.hpp"
#include "display_power.hpp"
#include "controller.hpp"
#include <charconv>
#include <stdexcept>
#include <iostream>
#include <string_view>

struct Options {
    int pin=17,idle=0,seconds=0,preview=0,sky=0;
    bool rescue=false,low=false,window=false,scan=true,glow=true,grid=false,simulate=false;
    Options(int argc,char** argv){
        for(int i=1;i<argc;i++){
            std::string_view arg=argv[i];
            auto number=[&](int lo,int hi){
                if(++i<argc){
                    std::string_view s=argv[i];
                    int n=0;
                    auto result=std::from_chars(s.begin(),s.end(),n);
                    if(result.ec==std::errc{}&&result.ptr==s.end()&&n>=lo&&n<=hi)return n;
                }
                throw std::runtime_error("Invalid value for "+std::string(arg));
            };
            if(arg=="--gpio")pin=number(0,27);
            else if(arg=="--active-low")low=true;
            else if(arg=="--idle")idle=number(1,86400);
            else if(arg=="--seconds")seconds=number(1,86400);
            else if(arg=="--weather")sky=number(0,6);
            else if(arg=="--scene")preview=number(0,lake::previewCount);
            else if(arg=="--rescue")rescue=true;
            else if(arg=="--window")window=true;
            else if(arg=="--no-scan")scan=false;
            else if(arg=="--no-glow")glow=false;
            else if(arg=="--grid")grid=true;
            else if(arg=="--simulate")simulate=true;
            else if(arg=="--no-gpio")pin=-1;
            else throw std::runtime_error("Unknown option "+std::string(arg));
        }
    }
};

void check(bool ok){
    if(!ok)throw std::runtime_error(SDL_GetError());
}

void grid(SDL_Renderer* r,int w,int h){
    check(SDL_SetRenderDrawColor(r,137,255,173,255));
    SDL_FRect border{0,0,float(w),float(h)};
    check(SDL_RenderRect(r,&border));
    for(int x:{w/4,w/2,3*w/4}){
        SDL_FPoint points[361];
        for(int i=0;i<=360;i++){
            double a=i*3.14159265/180;
            points[i]={float(x+h*.18*cos(a)),float(h*.5+h*.18*sin(a))};
        }
        check(SDL_RenderLines(r,points,361));
    }
}

void run(Options o){
    check(SDL_Init(SDL_INIT_VIDEO));
    SDL_Window* win=SDL_CreateWindow("PHOSPHOR",1280,720,o.window?0:SDL_WINDOW_FULLSCREEN);
    check(win);
    auto display=SDL_GetDisplayForWindow(win);
    auto driver=SDL_GetCurrentVideoDriver();
    if(!o.window&&std::string_view(driver)=="kmsdrm"){
        SDL_DisplayMode mode{};
        if(SDL_GetClosestFullscreenDisplayMode(display,1280,720,60,false,&mode)
           &&mode.w==1280&&mode.h==720){
            check(SDL_SetWindowFullscreenMode(win,&mode));
            check(SDL_SyncWindow(win));
        }
    }
    auto r=SDL_CreateRenderer(win,nullptr);
    check(r);
    auto tex=SDL_CreateTexture(r,SDL_PIXELFORMAT_XRGB8888,SDL_TEXTUREACCESS_STATIC,lake::W,lake::H);
    check(tex);
    check(SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST));
    SDL_HideCursor();
    int keyboards=0;
    SDL_free(SDL_GetKeyboards(&keyboards));
    SDL_Log("PHOSPHOR 1.0.0-rc.2 driver=%s renderer=%s keyboards=%d",driver,SDL_GetRendererName(r),keyboards);
    DisplayPower power(win);
    Motion sensor(o.simulate?-1:o.pin,o.low);
    Wake wake;
    runtime::Controller app(uint32_t(std::time(nullptr)));
    auto& ui=app.ui;
    app.preview=o.preview;app.sky=o.sky;app.grid=o.grid;
    app.scan=o.scan;app.glow=o.glow;
    if(o.rescue){ui.openRescue();app.grid=false;}
    lakeside::WeatherWorker weather(ui);
    lakeside::AgendaWorker calendar;
    lakeside::PhotoWorker photos;
    auto file=lakeside::preferences();
    if(!file.empty())ui.scores.load(file.parent_path()/"rescue-scores");
    if(ui.prefs.load(file))SDL_Log("Preferences loaded");
    else SDL_Log("Using default preferences");
    uint64_t lastTick=0;
    auto start=SDL_GetTicks();
    int oldSignal=-1,loggedPage=-1,loggedScene=-1;
    bool dirty=true,dim=false,blink=false,quit=false;
    SDL_Event e{};
    health::Watchdog watchdog;
    while(!quit){
        auto now=SDL_GetTicks()-start;
        if(now-lastTick>1000)health::record("slow_loop",now-lastTick);
        if(app.playing())ui.game.boost=(SDL_GetModState()&SDL_KMOD_SHIFT)!=0;
        app.advance(now,dim);
        lastTick=now;
        if(o.seconds&&now>=uint64_t(o.seconds)*1000)break;
        bool key=false;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_EVENT_QUIT||e.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED)quit=true;
            if(e.type==SDL_EVENT_WINDOW_EXPOSED||e.type==SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)dirty=true;
            if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST)app.blur();
            if(e.type==SDL_EVENT_KEY_UP){
                auto code=e.key.key;
                if(code==SDLK_SPACE)app.release(' ');
                if(code>=SDLK_A&&code<=SDLK_Z)app.release('A'+int(code-SDLK_A));
            }
            if(e.type!=SDL_EVENT_KEY_DOWN)continue;
            key=true;
            if(e.key.repeat)continue;
            auto code=e.key.key;
            if(code==SDLK_C&&(e.key.mod&SDL_KMOD_CTRL)){
                SDL_Log("Ctrl+C exit");
                quit=true;
                break;
            }
            // Keep the first letter if typing RESCUE wakes the clock.
            if(dim&&code!=SDLK_R&&ui.input.empty())continue;
            if(ui.page==lakeside::Lake&&code==SDLK_ESCAPE&&ui.input.empty())continue;
            int action=0;
            if(code>=SDLK_0&&code<=SDLK_9)action=int(code);
            if(code>=SDLK_A&&code<=SDLK_Z)action='A'+int(code-SDLK_A);
            switch(code){
                case SDLK_TAB:action=lakeside::Tab;break;
                case SDLK_SPACE:action=' ';break;
                case SDLK_ESCAPE:action=lakeside::Escape;break;
                case SDLK_UP:action=lakeside::Up;break;
                case SDLK_DOWN:action=lakeside::Down;break;
                case SDLK_LEFT:action=lakeside::Left;break;
                case SDLK_RIGHT:action=lakeside::Right;break;
                case SDLK_RETURN:case SDLK_KP_ENTER:action=lakeside::Enter;break;
                case SDLK_BACKSPACE:action=lakeside::Erase;break;
            }
            int previousSky=app.sky;
            if(app.press(action,now)==runtime::Controller::Save::Preferences){
                ui.saveFailed=!ui.prefs.save(file);
                if(ui.saveFailed)SDL_Log("Could not save preferences");
            }
            if(app.sky!=previousSky)SDL_Log("Weather mode %s",effects::labels[app.sky]);
        }
        if(quit)break;
        if(weather.poll(ui,now))app.invalidate();
        if(calendar.poll(ui,now))app.invalidate();
        if(app.expire(now)&&!ui.shake)SDL_Log("Idle return to clock");
        Signal state=!ui.prefs[lakeside::MotionOn]?Signal::missing:
                     o.simulate?Signal::idle:sensor.read();
        if(int(state)!=oldSignal){
            SDL_Log("BCM %d %s",o.pin,state==Signal::missing?"unavailable, keeping clock bright":state==Signal::active?"active":"idle");
            oldSignal=int(state);
        }
        int timeout=o.idle?o.idle:60*lakeside::dimMinutes[ui.prefs[lakeside::DimAfter]];
        bool nextDim=wake.dim(now,uint64_t(timeout)*1000,state,key)&&ui.page==lakeside::Lake;
        if(dim!=nextDim){
            health::record(nextDim?"dim":"wake");
            dim=nextDim;dirty=true;
            SDL_Log("Display %s at %llu ms",dim?"dim":"awake",(unsigned long long)now);
        }
        // Avoid page flips on a disabled CRTC. Keep polling input and both
        // data workers while the monitor sleeps.
        bool standby=dim&&ui.prefs[lakeside::MotionOn]==2;
        if(photos.poll(ui,now,app.album()&&!standby))app.invalidate();
        if(power.sleep(standby)){
            if(!standby)throw std::runtime_error("Could not wake HDMI");
            app.invalidate();
            watchdog.tick(now);
            SDL_Delay(100);
            continue;
        }
        auto view=app.render(now,std::time(nullptr),dim);
        if(loggedPage!=ui.page||loggedScene!=app.preview){
            SDL_Log("Page %s scene %d",ui.page==lakeside::Lake?"LAKE":ui.page==lakeside::Menu?"MENU":
                    ui.page==lakeside::Rescue?"RESCUE":lakeside::commands[ui.page-lakeside::Weather],app.preview);
            loggedPage=ui.page;loggedScene=app.preview;
        }
        if(view.updated){
            check(SDL_UpdateTexture(tex,nullptr,view.pixels,lake::W*4));
            dirty=true;
        }
        if(view.cursor!=blink){blink=view.cursor;dirty=true;}
        if(dirty){
            int w,h;
            check(SDL_GetRenderOutputSize(r,&w,&h));
            check(SDL_SetRenderDrawColor(r,2,12,9,255));
            check(SDL_RenderClear(r));
            if(app.grid)grid(r,w,h);
            else{
                float scale=std::min(w/640.f,h/360.f);
                if(scale>=1)scale=std::floor(scale);
                SDL_FRect dest{(w-640*scale)/2,(h-360*scale)/2,640*scale,360*scale};
                Uint8 level=view.brightness;
                check(SDL_SetTextureColorMod(tex,level,level,level));
                check(SDL_RenderTexture(r,tex,nullptr,&dest));
                if(blink){
                    SDL_FRect block{dest.x+view.x*scale,dest.y+view.y*scale,10*scale,14*scale};
                    auto color=view.color;
                    auto channel=[&](int shift){return Uint8(((color>>shift)&255)*level/255);};
                    check(SDL_SetRenderDrawColor(r,channel(16),channel(8),channel(0),255));
                    check(SDL_RenderFillRect(r,&block));
                }
            }
            check(SDL_RenderPresent(r));
            static bool logged=false;
            if(!logged){
                auto mode=SDL_GetCurrentDisplayMode(display);
                SDL_Log("Output %dx%d, display %.2f Hz, scene=%d, grid=%d",w,h,mode?mode->refresh_rate:0,app.preview,app.grid);
                health::record("ready");
                logged=true;
            }
            dirty=false;
        }
        // Only signal progress after a complete pass through the display loop.
        watchdog.tick(now);
        auto elapsed=SDL_GetTicks()-start;
        int delay=std::min(100,app.delay(elapsed));
        SDL_WaitEventTimeout(nullptr,photos.busy()?std::min(delay,3):delay);
    }
    power.sleep(false);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
}

int main(int argc,char** argv){
    try{run(Options(argc,argv));}
    catch(const std::exception& ex){
        health::record("exception");
        std::cerr<<"PHOSPHOR exception: "<<ex.what()<<std::endl;
        SDL_Quit();
        return 1;
    }
    catch(...){
        health::record("unknown_exception");
        std::cerr<<"PHOSPHOR unknown exception"<<std::endl;
        SDL_Quit();
        return 1;
    }
    SDL_Quit();
    return 0;
}
