#include "../lakeside.hpp"
#include <emscripten.h>

namespace {
using namespace lakeside;
UI ui;
Screen frame;
effects::Layer animation;
std::array<uint32_t,lake::W*lake::H> rgba;
constexpr auto settings="/tmp/settings";
int preview=0,sky=0,brightness=255;
bool grid=false,dirty=true;
double elapsed=0,demoEnd=21;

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

void resetPreview(){
    grid=false;preview=sky=0;demoEnd=0;
    ui.artPreview=-1;ui.moonPreview=false;
}

void calibration(){
    frame.box(0,0,640,360,1,lake::bg);
    for(int x:{160,320,480})for(int i=0;i<720;i++){
        double a=i*3.14159265/360;
        frame.box(x+65*cos(a),180+65*sin(a),1,1);
    }
    for(int y:{0,359})frame.box(0,y,640,1);
    for(int x:{0,639})frame.box(x,0,1,360);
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
    if(reduced||!ui.prefs[Animation])demoEnd=0;
}

EMSCRIPTEN_KEEPALIVE const uint32_t* pixels(){return rgba.data();}
EMSCRIPTEN_KEEPALIVE uint32_t* photo(){
    ui.photo.resize(rgba.size());
    ui.photoMissing=false;
    dirty=true;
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
    if(grid)return "Calibration";
    constexpr const char* names[]={"Clock","Menu","Weather","Today","Settings","About"};
    return names[ui.page];
}

EMSCRIPTEN_KEEPALIVE int option(int index){
    const int values[]={ui.artPreview<0?ui.prefs[Backdrop]:ui.artPreview,preview,sky,
                        ui.prefs[Clock],ui.prefs[Animation],brightness};
    return values[index];
}

EMSCRIPTEN_KEEPALIVE int configure(int index,int value){
    grid=false;
    dirty=true;
    if(value<0)return 0;
    if(index==1){if(value>lake::previewCount)return 0;preview=value;return 0;}
    if(index==2){if(value>6)return 0;sky=value;return 0;}
    int setting=index==0?Backdrop:index==3?Clock:Animation;
    if(value>=Settings::choices[setting])return 0;
    if(setting==Backdrop)ui.artPreview=-1;
    if(setting==Animation)demoEnd=0;
    ui.prefs.value[setting]=value;
    return ui.prefs.save(settings)?1:0;
}

EMSCRIPTEN_KEEPALIVE void blur(){
    if(ui.page==Rescue)ui.game.pause();
    dirty=true;
}

EMSCRIPTEN_KEEPALIVE int key(int k,bool down,double ms){
    if(k==16){ui.game.boost=down;return 0;}
    if(!down){
        if(ui.page==Rescue)ui.game.key(k,false);
        return 0;
    }
    dirty=true;
    if(ui.page==Lake&&!ui.clockTyping()){
        if(k!='G')grid=false;
        if(k=='G')grid=!grid;
        if(k=='A')demoEnd=elapsed+21;
        if(k=='W')sky=(sky+1)%7;
        if(k>='0'&&k<='6')preview=k-'0';
        if(k=='0'||k==' ')resetPreview();
    }
    if(ui.page==Preferences&&ui.row==Location&&k==Enter&&!ui.confirmReset)return 0;
    bool score=ui.page==Rescue&&ui.game.entering(ui.scores)&&k==Enter&&ui.game.initials.size()==3;
    bool save=ui.press(k,uint64_t(ms));
    if(ui.page==Rescue)resetPreview();
    if(save)return ui.prefs.save(settings)?1:0;
    return score&&!ui.scores.saveFailed?2:0;
}

EMSCRIPTEN_KEEPALIVE int render(double ms,double delta){
    auto now=std::time(nullptr);
    auto local=*std::localtime(&now);
    static std::time_t minute=-1;
    if(now/60!=minute||ui.refreshAgenda){
        samples(local,now);
        ui.refreshAgenda=false;
        minute=now/60;dirty=true;
    }
    if(ui.expire(uint64_t(ms)))dirty=true;
    if(ui.page==Rescue&&ui.game.active()){
        ui.game.advance(delta);
        dirty=true;
    }
    brightness=ui.level(false,local.tm_hour);
    bool playing=ui.page==Rescue&&ui.game.active();
    bool clock=ui.page==Lake&&!grid;
    if(clock)elapsed+=delta;
    bool picture=ui.scene(now)==lake::Photos&&!ui.photo.empty()&&!preview&&!sky;
    bool moving=clock&&!picture&&(ui.prefs[Animation]||elapsed<demoEnd);
    if(frame.moving!=moving)dirty=true;
    auto air=effects::conditions(ui.report,now,sky);
    if(dirty){
        frame.moving=moving;
        if(grid)calibration();
        else frame.render(lake::sceneTime(local,preview),ui,true,true,preview!=0,air.cover,now,sky!=0);
        dirty=false;
    }
    auto color=phosphor(ui.prefs[Tone]);
    const auto* source=frame.pixels.data();
    effects::Activity activity;
    if(moving)activity=effects::Activity(ui.scene(now),elapsed,790,elapsed<demoEnd?21-(demoEnd-elapsed):-1);
    if(clock&&!picture&&(moving||sky))
        source=animation.compose(frame,air,moving?elapsed:0,color,ui.prefs[Scan],sky,activity);
    // Convert XRGB words to little-endian canvas RGBA.
    for(size_t i=0;i<rgba.size();++i){
        auto c=source[i];
        rgba[i]=0xff000000u|((c&255)<<16)|(c&0xff00)|((c>>16)&255);
    }
    if(!grid&&!ui.shake&&!ui.shortcuts&&ui.page<=Menu&&int(ms/600)%2==0){
        int x=(clock?44+frame.shift.x:54)+12*int(ui.input.size());
        int y=clock?328+frame.shift.y:121;
        for(int j=0;j<14;j++)std::fill_n(rgba.begin()+(y+j)*640+x,10,
            0xff000000u|((color&255)<<16)|(color&0xff00)|((color>>16)&255));
    }
    if(playing)return 0;
    if(ui.shake)return 45;
    if(!moving)return ui.page<=Menu?300:1000;
    return air.interval()?std::min(activity.interval(),air.interval()):activity.interval();
}
}
