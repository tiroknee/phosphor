#include "controller.hpp"
#include <emscripten.h>

namespace {
using namespace lakeside;
runtime::Controller app(790);
auto& ui=app.ui;
std::array<uint32_t,lake::W*lake::H> rgba;
constexpr auto settings="/tmp/settings";
int brightness=255;

void samples(std::tm local,std::time_t now){
    auto& r=ui.report;
    r.city="SAMPLE";
    r.lat=47.6;
    // Keep the sample's solar noon near noon in the visitor's time zone.
    r.lon=local.tm_gmtoff/240.;
    r.celsius=16;r.wind=12;r.direction=225;r.code=0;r.stamp=now;
    auto& a=ui.agenda;
    a.connected=true;
    a.stamp=now;
    a.days.clear();
    a.first=format(dayAt(local,-7),"%Y%m%d");
    a.limit=format(dayAt(local,8),"%Y%m%d");
    for(int i=-7;i<=7;i++){
        auto day=dayAt(local,i);
        auto& events=a.days[format(day,"%Y%m%d")];
        auto add=[&](int hour,const char* title){
            auto t=day;
            t.tm_hour=hour;t.tm_isdst=-1;
            auto start=std::mktime(&t);
            events.push_back({hour*60,start,start+3600,title});
        };
        add(9,i%2?"FERRY TO SEATTLE":"COFFEE");
        add(12,"LUNCH AT THE PIER");
        add(15,"WATERFRONT WALK");
        add(19,i%2?"MOVIE NIGHT":"APPLE II CLUB");
        if(i>=0&&i<4){
            constexpr int codes[]={0,63,3,1};
            r.days[i]={(day.tm_year+1900)*10000+(day.tm_mon+1)*100+day.tm_mday,codes[i],19.-i,10.-i};
        }
    }
}

uint32_t canvasColor(lake::Color c){
    return 0xff000000u|((c&255)<<16)|(c&0xff00)|((c>>16)&255);
}

void calibration(){
    static lake::Frame frame;
    frame.box(0,0,640,360,1,lake::bg);
    for(int x:{160,320,480})for(int i=0;i<720;i++){
        double a=i*3.14159265/360;
        frame.box(x+65*cos(a),180+65*sin(a),1,1);
    }
    for(int y:{0,359})frame.box(0,y,640,1);
    for(int x:{0,639})frame.box(x,0,1,360);
    std::transform(frame.pixels.begin(),frame.pixels.end(),rgba.begin(),canvasColor);
}
}

extern "C" {
EMSCRIPTEN_KEEPALIVE void init(bool reduced){
    ui.browserDemo=true;
    ui.prefs.value[Backdrop]=lake::Seattle;
    ui.prefs.value[Animation]=!reduced;
    ui.prefs.load(settings);
    ui.scores.load("/tmp/scores");
    ui.notice="SAMPLE LOCATION ONLY";
    ui.photoMissing=true;
    app.demo(!reduced&&ui.prefs[Animation]);
}

EMSCRIPTEN_KEEPALIVE const uint32_t* pixels(){return rgba.data();}
EMSCRIPTEN_KEEPALIVE uint32_t* photo(){
    ui.photo.resize(rgba.size());
    ui.photoMissing=false;
    app.invalidate();
    return ui.photo.data();
}

EMSCRIPTEN_KEEPALIVE const char* screen(){
    if(ui.page==Rescue){
        auto& g=ui.game;
        if(g.showScores)return "Scores";
        if(g.entering(ui.scores))return "Initials";
        if(g.paused)return "Paused";
        if(g.stage==rescue::Stage::Select)return "Sound Rescue";
        if(g.stage==rescue::Stage::Complete)return "Shift complete";
        if(g.stage==rescue::Stage::Over)return "Game over";
        return g.mode==rescue::Mode::Free?"Free Play":"Arcade";
    }
    if(ui.shortcuts)return "Clock keys";
    if(ui.confirmReset)return "Restore defaults";
    if(app.grid)return "Calibration";
    constexpr const char* names[]={"Clock","Menu","Weather","Today","Settings","About"};
    return names[ui.page];
}

EMSCRIPTEN_KEEPALIVE int option(int index){
    const int values[]={ui.artPreview<0?ui.prefs[Backdrop]:ui.artPreview,app.preview,app.sky,
                        ui.prefs[Clock],ui.prefs[Animation],brightness};
    return values[index];
}

EMSCRIPTEN_KEEPALIVE int configure(int index,int value){
    app.grid=false;
    app.invalidate();
    if(value<0)return 0;
    if(index==1){if(value>lake::previewCount)return 0;app.setPreview(value);return 0;}
    if(index==2){if(value>6)return 0;app.setSky(value);return 0;}
    int setting=index==0?Backdrop:index==3?Clock:Animation;
    if(value>=Settings::choices[setting])return 0;
    if(setting==Backdrop)ui.artPreview=-1;
    if(setting==Animation)app.demo(false);
    ui.prefs.value[setting]=value;
    return ui.prefs.save(settings)?1:0;
}

EMSCRIPTEN_KEEPALIVE void blur(){app.blur();}
EMSCRIPTEN_KEEPALIVE void rebase(double ms){app.rebase(uint64_t(ms));}

EMSCRIPTEN_KEEPALIVE int key(int k,bool down,double ms){
    app.advance(uint64_t(ms));
    if(k==16){ui.game.boost=down;return 0;}
    if(!down){app.release(k);return 0;}
    if(ui.page==Preferences&&ui.row==Location&&k==Enter&&!ui.confirmReset)return 0;
    auto result=app.press(k,uint64_t(ms));
    if(result==runtime::Controller::Save::Preferences)return ui.prefs.save(settings)?1:0;
    return result==runtime::Controller::Save::Scores?2:0;
}

EMSCRIPTEN_KEEPALIVE int render(double ms){
    auto tick=uint64_t(ms);
    app.advance(tick);
    auto now=std::time(nullptr);
    static std::time_t minute=-1;
    if(now/60!=minute||ui.refreshAgenda){
        samples(*std::localtime(&now),now);
        ui.refreshAgenda=false;
        minute=now/60;
        app.invalidate();
    }
    app.expire(tick);
    auto view=app.render(tick,now);
    brightness=view.brightness;
    if(app.grid)calibration();
    else{
        std::transform(view.pixels,view.pixels+rgba.size(),rgba.begin(),canvasColor);
        if(view.cursor)for(int j=0;j<14;j++)
            std::fill_n(rgba.begin()+(view.y+j)*lake::W+view.x,10,canvasColor(view.color));
    }
    // requestAnimationFrame drives flight. The controller decides when to
    // actually produce another frame, even on high-refresh-rate displays.
    return app.playing()?0:app.delay(tick);
}
}
