#include <SDL3/SDL.h>
#include "health.hpp"
#include "weather_worker.hpp"
#include "agenda_worker.hpp"
#include "photo_worker.hpp"
#include "motion.hpp"
#include "display_power.hpp"
#include "effects.hpp"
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
    lakeside::Screen frame;
    lakeside::UI ui;
    if(o.rescue){ui.page=lakeside::Rescue;ui.game.start(rescue::Mode::Free,true);o.grid=false;}
    lakeside::WeatherWorker weather(ui);
    lakeside::AgendaWorker calendar;
    lakeside::PhotoWorker photos;
    auto file=lakeside::preferences();
    if(!file.empty())ui.scores.load(file.parent_path()/"rescue-scores");
    if(ui.prefs.load(file))SDL_Log("Preferences loaded");
    else SDL_Log("Using default preferences");
    effects::Layer animation;
    uint64_t nextFrame=0,skyStart=0,activeMs=0,lastTick=0,demoUntil=0;
    const auto seed=uint32_t(std::time(nullptr));
    double previousCover=-1;
    auto start=SDL_GetTicks();
    int lastMinute=-1,oldSignal=-1;
    bool dirty=true,dim=false,blink=false,quit=false;
    SDL_Event e{};
    health::Watchdog watchdog;
    while(!quit){
        auto now=SDL_GetTicks()-start;
        if(now-lastTick>1000)health::record("slow_loop",now-lastTick);
        if(!dim&&ui.page==lakeside::Lake&&!o.grid)activeMs+=now-lastTick;
        if(ui.page==lakeside::Rescue&&ui.game.active()){
            ui.game.boost=(SDL_GetModState()&SDL_KMOD_SHIFT)!=0;
            ui.game.advance((now-lastTick)/1000.);
            if(!ui.game.active())lastMinute=-1;
        }
        lastTick=now;
        if(o.seconds&&now>=uint64_t(o.seconds)*1000)break;
        bool key=false;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_EVENT_QUIT||e.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED)quit=true;
            if(e.type==SDL_EVENT_WINDOW_EXPOSED||e.type==SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)dirty=true;
            if(ui.page==lakeside::Rescue){
                if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){
                    ui.game.pause();
                    lastMinute=-1;
                }
                if(e.type==SDL_EVENT_KEY_UP){
                    auto code=e.key.key;
                    if(code==SDLK_SPACE)ui.game.key(' ',false);
                    if(code>=SDLK_A&&code<=SDLK_Z)ui.game.key('A'+int(code-SDLK_A),false);
                }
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
            if(ui.page==lakeside::Lake&&!ui.clockTyping()){
                if(code==SDLK_ESCAPE&&ui.input.empty())continue;
                if(code>=SDLK_A&&code<=SDLK_Z&&code!=SDLK_G)o.grid=false;
                if(code==SDLK_G)o.grid=!o.grid;
                if(code==SDLK_A)demoUntil=activeMs+21000;
                if(code==SDLK_0||code==SDLK_SPACE)demoUntil=0;
                if(code==SDLK_W||code==SDLK_0||code==SDLK_SPACE){
                    o.sky=code==SDLK_W?(o.sky+1)%7:0;
                    o.grid=false;skyStart=activeMs;
                    SDL_Log("Weather mode %s",effects::labels[o.sky]);
                }
                if(code>=SDLK_0&&code<=SDLK_0+lake::previewCount){
                    o.preview=code-SDLK_0;
                    o.grid=false;
                }
                if(code==SDLK_SPACE){o.grid=false;o.preview=0;}
            }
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
            if(ui.press(action,now)){
                ui.saveFailed=!ui.prefs.save(file);
                if(ui.saveFailed)SDL_Log("Could not save preferences");
            }
            if(ui.page==lakeside::Rescue&&action==lakeside::Enter){
                o.preview=o.sky=0;
                demoUntil=0;
            }
            lastMinute=-1;
            dirty=true;
        }
        if(quit)break;
        if(weather.poll(ui,now))lastMinute=-1;
        if(calendar.poll(ui,now))lastMinute=-1;
        if(ui.expire(now)){
            lastMinute=-1;
            if(!ui.shake)SDL_Log("Idle return to clock");
        }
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
        bool album=ui.page==lakeside::Lake&&!o.grid&&!o.preview&&!o.sky&&ui.artPreview<0;
        if(photos.poll(ui,now,album&&!standby))lastMinute=-1;
        if(power.sleep(standby)){
            if(!standby)throw std::runtime_error("Could not wake HDMI");
            lastMinute=-1;
            watchdog.tick(now);
            SDL_Delay(100);
            continue;
        }
        auto wall=std::time(nullptr);
        auto local=*std::localtime(&wall);
        int hour=local.tm_hour;
        int minute=local.tm_yday*1440+local.tm_hour*60+local.tm_min;
        const bool lakeView=ui.page==lakeside::Lake&&!o.grid;
        bool photo=album&&ui.scene(wall)==lake::Photos&&!ui.photo.empty();
        auto air=lakeView&&!photo?effects::conditions(ui.report,wall,o.sky):effects::Air{};
        bool demo=activeMs<demoUntil;
        bool animate=lakeView&&!photo&&(ui.prefs[lakeside::Animation]||demo);
        effects::Activity activity;
        if(animate){
            int scene=ui.scene(wall);
            if(scene==lake::Photos)scene=lake::Lake;
            activity=effects::Activity(scene,activeMs/1000.,seed,
                demo?21.-(demoUntil-activeMs)/1000.:-1.);
        }
        bool playing=ui.page==lakeside::Rescue&&ui.game.active();
        bool refresh=(playing&&now>=nextFrame)||lastMinute!=minute||air.cover!=previousCover||frame.moving!=animate;
        frame.moving=animate;
        if(refresh){
            local=lake::sceneTime(local,o.preview);
            static int loggedPage=-1,loggedScene=-1;
            if(loggedPage!=ui.page||loggedScene!=o.preview){
                SDL_Log("Page %s scene %d",ui.page==lakeside::Lake?"LAKE":ui.page==lakeside::Menu?"MENU":
                        ui.page==lakeside::Rescue?"RESCUE":lakeside::commands[ui.page-lakeside::Weather],o.preview);
                loggedPage=ui.page;loggedScene=o.preview;
            }
            frame.render(local,ui,o.scan,o.glow,o.preview!=0,air.cover,wall,o.sky!=0);
            lastMinute=minute;
            previousCover=air.cover;
        }
        int interval=playing?16:activity.interval();
        if(air.interval()&&animate)interval=std::min(interval,air.interval());
        if(dim)interval=0;
        if(refresh||(interval&&now>=nextFrame)){
            auto pixels=static_cast<const lake::Color*>(frame.pixels.data());
            if(lakeView&&(animate||o.sky||air.interval()))
                pixels=animation.compose(frame,air,animate?(activeMs-skyStart)/1000.:0.,
                    lakeside::phosphor(ui.prefs[lakeside::Tone]),o.scan&&ui.prefs[lakeside::Scan],o.sky,activity);
            check(SDL_UpdateTexture(tex,nullptr,pixels,lake::W*4));
            nextFrame=now+interval;
            dirty=true;
        }
        bool cursor=!dim&&!o.grid&&!ui.shake&&!ui.shortcuts&&ui.page<=lakeside::Menu&&now%1200<750;
        if(cursor!=blink){blink=cursor;dirty=true;}
        if(dirty){
            int w,h;
            check(SDL_GetRenderOutputSize(r,&w,&h));
            check(SDL_SetRenderDrawColor(r,2,12,9,255));
            check(SDL_RenderClear(r));
            if(o.grid)grid(r,w,h);
            else{
                float scale=std::min(w/640.f,h/360.f);
                if(scale>=1)scale=std::floor(scale);
                SDL_FRect dest{(w-640*scale)/2,(h-360*scale)/2,640*scale,360*scale};
                Uint8 level=ui.level(dim,hour);
                check(SDL_SetTextureColorMod(tex,level,level,level));
                check(SDL_RenderTexture(r,tex,nullptr,&dest));
                if(blink){
                    int x=(ui.page==lakeside::Lake?44+frame.shift.x:54)+12*int(ui.input.size());
                    int y=ui.page==lakeside::Lake?328+frame.shift.y:121;
                    SDL_FRect block{dest.x+x*scale,dest.y+y*scale,10*scale,14*scale};
                    auto color=lakeside::phosphor(ui.prefs[lakeside::Tone]);
                    auto channel=[&](int shift){return Uint8(((color>>shift)&255)*level/255);};
                    check(SDL_SetRenderDrawColor(r,channel(16),channel(8),channel(0),255));
                    check(SDL_RenderFillRect(r,&block));
                }
            }
            check(SDL_RenderPresent(r));
            static bool logged=false;
            if(!logged){
                auto mode=SDL_GetCurrentDisplayMode(display);
                SDL_Log("Output %dx%d, display %.2f Hz, scene=%d, grid=%d",w,h,mode?mode->refresh_rate:0,o.preview,o.grid);
                health::record("ready");
                logged=true;
            }
            dirty=false;
        }
        // Only signal progress after a complete pass through the display loop.
        watchdog.tick(now);
        auto elapsed=SDL_GetTicks()-start;
        int delay=interval?int(std::min<uint64_t>(100,nextFrame>elapsed?nextFrame-elapsed:1)):100;
        if(ui.shake)delay=std::min(delay,15);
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
