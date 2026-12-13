#pragma once
#include "lake.hpp"
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <sstream>

namespace lakeside {
namespace fs=std::filesystem;
using std::string;
using std::to_string;

enum Setting { Units, Tone, Clock, Scan, Glow, Brightness, MotionOn, DimAfter, IdleReturn, Count };
inline constexpr int dimMinutes[]={1,5,10,15,30};
inline constexpr int idleSeconds[]={30,60,120,300};
inline constexpr const char* names[]={"UNITS","PHOSPHOR","CLOCK","SCANLINES","GLOW",
    "BRIGHTNESS","MOTION","DIM AFTER","IDLE RETURN"};

inline fs::path preferences(){
    const char* base=std::getenv("XDG_CONFIG_HOME");
    const char* home=std::getenv("HOME");
    if(base&&*base=='/')return fs::path(base)/"phosphor/settings";
    if(home&&*home)return fs::path(home)/".config/phosphor/settings";
    return {};
}

struct Settings {
    std::array<int,Count> value{0,0,0,1,1,10,1,1,2};
    static constexpr int choices[Count]={2,3,2,2,2,11,2,5,4};
    int operator[](int i) const{return value.at(i);}
    void change(int i,int step){
        int n=choices[i];
        value[i]=i==Brightness?std::clamp(value[i]+step,0,n-1):(value[i]+n+step)%n;
    }
    string label(int i)const{
        int v=value[i];
        switch(i){
            case Units:return v?"METRIC   ~C  KM/H":"IMPERIAL ~F  MPH";
            case Tone:return v==0?"GREEN":v==1?"AMBER":"PAPERWHITE";
            case Clock:return v?"24 HOUR":"12 HOUR";
            case Brightness:return to_string(10*v)+"%";
            case DimAfter:return to_string(dimMinutes[v])+" MIN";
            case IdleReturn:return v?to_string(idleSeconds[v]/60)+" MIN":"30 SEC";
            default:return v?"ON":"OFF";
        }
    }
    bool load(const fs::path& file){
        std::ifstream in(file);
        string version;
        if(!(in>>version)||version!="PHOSPHOR1")return false;
        auto parsed=value;
        for(int i=0;i<Count;++i)
            if(!(in>>parsed[i])||parsed[i]<0||parsed[i]>=choices[i])return false;
        if(in>>version)return false;
        value=parsed;
        return true;
    }
    bool save(const fs::path& file)const{
        if(file.empty())return false;
        std::error_code ec;
        fs::create_directories(file.parent_path(),ec);
        if(ec)return false;
        auto temp=file;
        temp+=".tmp";
        std::ofstream out(temp);
        out<<"PHOSPHOR1";
        for(int v:value)out<<' '<<v;
        out<<'\n';
        out.close();
        if(!out)return false;
        fs::rename(temp,file,ec);
        return !ec;
    }
};

enum Page { Lake, Menu, Weather, Today, Preferences, About };
inline constexpr const char* commands[]={"WEATHER","TODAY","SETTINGS","ABOUT"};
enum Key { Left=256,Right,Up,Down,Enter,Escape,Erase };

struct UI {
    Page page=Lake;
    Settings prefs;
    string input;
    int pick=0,row=0,offset=0;
    uint64_t lastKey=0;
    bool unknown=false,saveFailed=false;
    void home(){
        page=Lake;input.clear();unknown=false;offset=0;pick=0;
    }
    bool expire(uint64_t now){
        if(page==Lake||now-lastKey<uint64_t(idleSeconds[prefs[IdleReturn]])*1000)return false;
        home();
        return true;
    }
    // Only preference edits require a disk write.
    bool press(int k,uint64_t now){
        lastKey=now;
        if(page==Lake){
            if(k==' ')page=Menu;
            return false;
        }
        if(k==Escape){
            if(page==Menu)home();
            else page=Menu;
            input.clear();unknown=false;
            return false;
        }
        int step=(k==Right||k==Down)?1:(k==Left||k==Up)?-1:0;
        if(page==Menu){
            unknown=false;
            if(step){pick=(pick+step+4)%4;input.clear();}
            if(k==Erase&&!input.empty())input.pop_back();
            if(k>='A'&&k<='Z'&&input.size()<22)input+=char(k);
            if(!input.empty()){
                for(int n=0;n<4;n++)if(string(commands[n]).find(input)==0)pick=n;
            }
            if(k==Enter){
                if(!input.empty()&&input!=commands[pick])unknown=true;
                else {page=Page(Weather+pick);row=offset=0;}
                input.clear();
            }
        }else if(page==Today){
            if(k==Left||k==Right)offset=std::clamp(offset+step,-3650,3650);
            if(k=='T')offset=0;
        }else if(page==Preferences){
            if(k==Up||k==Down)row=(row+step+Count)%Count;
            if(k==Left||k==Right||k==Enter){
                if(k==Enter&&row==Brightness&&prefs[row]==10)prefs.value[row]=0;
                else prefs.change(row,k==Enter?1:step);
                return true;
            }
        }
        return false;
    }
    // Preserve a readable path back to settings even at zero clock brightness.
    int level(bool dim)const{
        int v=page==Lake?prefs[Brightness]:std::max(3,prefs[Brightness]);
        return (dim?64:255)*v/10;
    }
};

inline string format(std::tm t,const char* pattern){
    char buffer[64]={};
    std::strftime(buffer,sizeof buffer,pattern,&t);
    for(char& c:buffer)if(c>='a'&&c<='z')c-=32;
    return buffer;
}
inline std::tm dayAt(std::tm day,int delta){
    day.tm_hour=12;day.tm_min=day.tm_sec=0;day.tm_isdst=-1;
    day.tm_mday+=delta;
    std::mktime(&day);
    return day;
}
inline string temperature(int f,bool metric){
    return to_string(metric?int(std::round((f-32)*5./9)):f);
}
inline lake::Color phosphor(int tone){
    return tone==1?0xffbe61:tone==2?0xfff5da:lake::ink;
}

struct Screen:lake::Frame {
    using Frame::text;
    void band(int x,int y,int w,const string& label,bool on){
        if(on)box(x,y,w,26);
        text(label,x+w/2,y+6,2,on?1:.9,true,on?lake::bg:lake::ink);
    }
    void menu(const UI& ui){
        for(int y=0;y<250;y+=2)
            box(0,y,640,2,.96*(1-lake::smooth((y-165)/85.)),lake::bg);
        text(ui.unknown?"UNKNOWN COMMAND":"READY",30,83,2,.9);
        text("> "+ui.input,30,121,2);
        int x=30;
        for(int i=0;i<4;i++){
            int width=string(commands[i]).size()*12+24;
            band(x,164,width,commands[i],ui.pick==i);
            x+=width+61;
        }
    }
    void weather(std::tm local,bool metric){
        auto temp=[&](int f){return temperature(f,metric);};
        text(temp(48)+(metric?"~C":"~F"),32,96,8);
        const char* rain[]={"0000111100000","0001111110000","0111111111100","1111111111110",
                            "1111111111111","0000000000000","0010010010000","0100100100000"};
        for(int j=0;j<8;j++)for(int i=0;i<13;i++)
            if(rain[j][i]=='1')box(217+i*4,104+j*4,4,4);
        text("LIGHT RAIN",34,173,3);
        text("HIGH "+temp(52)+"   LOW "+temp(41),34,216,2,.86);
        text(metric?"WIND NW  13 KM/H":"WIND NW  8 MPH",34,249,2,.86);
        box(293,86,2,178,.4);
        text("NEXT THREE DAYS",325,90,2,.78);
        const char* sky[]={"RAIN","CLOUDY","CLEAR"};
        int hi[]={50,49,46},lo[]={42,38,35};
        for(int i=0;i<3;i++){
            int y=137+i*44;
            text(format(dayAt(local,i+1),"%a"),325,y,2);
            text(sky[i],390,y,2);
            auto range=temp(hi[i])+" / "+temp(lo[i]);
            text(range,610-int(range.size())*12,y,2);
        }
        text("SAMPLE FORECAST",430,316,2,.8);
    }
    void today(std::tm local,int offset,bool military){
        auto day=dayAt(local,offset);
        text(format(day,"%A"),132,88,3,1,true);
        text(format(day,"%d"),132,132,13,1,true);
        text(format(day,"%b %Y"),132,248,2,.88,true,lake::ink,2);
        box(244,84,2,186,.45);
        struct Event {int delta,hour,minute;const char* title;};
        constexpr Event demo[]={{-2,18,30,"DINNER WITH FRIENDS"},{-1,8,0,"COFFEE"},
            {-1,15,30,"LIBRARY PICKUP"},{0,9,30,"FARMERS MARKET"},{0,14,0,"APPLE II CLUB"},
            {0,19,0,"MOVIE NIGHT"},{1,10,30,"BRUNCH AT THE CAFE"},{1,16,0,"WALK BY THE LAKE"},
            {2,9,0,"DESIGN REVIEW"},{2,13,30,"PROJECT CHECK-IN"}};
        int y=87;
        for(auto ev:demo)if(ev.delta==offset){
            day.tm_hour=ev.hour;day.tm_min=ev.minute;
            text(format(day,military?"%H:%M":"%I:%M %p"),276,y,2,.78);
            text(ev.title,276,y+23,3);
            y+=66;
        }
        if(y==87)text("NO EVENTS",442,167,3,.8,true);
        text("SAMPLE AGENDA",30,316,2,.8);
        text("T TODAY    LEFT/RIGHT DAY",310,316,2);
    }
    void settings(const UI& ui){
        for(int i=0;i<Count;i++){
            int y=71+i*24;
            if(i==ui.row)box(30,y,580,22);
            auto color=i==ui.row?lake::bg:lake::ink;
            text(names[i],44,y+4,2,1,false,color);
            text(ui.prefs.label(i),328,y+4,2,1,false,color);
        }
        text(ui.saveFailed?"SAVE FAILED":"UP/DOWN SELECT    LEFT/RIGHT CHANGE",30,316,2,.9);
    }
    void render(std::tm local,const UI& ui,bool scan=true,bool glow=true){
        auto& p=ui.prefs;
        if(ui.page==Lake)draw(local,false,false,p[Clock]);
        else{
            std::fill(pixels.begin(),pixels.end(),lake::bg);
            string title=ui.page==Menu?"PHOSPHOR":commands[ui.page-Weather];
            if(ui.page==Menu){
                landscape(local.tm_hour+local.tm_min/60.);
                menu(ui);
            }else{
                box(30,293,580,2,.55);
                if(ui.page==Weather)weather(local,p[Units]);
                if(ui.page==Today){
                    title=ui.offset==0?"TODAY":ui.offset==-1?"YESTERDAY":ui.offset==1?"TOMORROW":"AGENDA";
                    today(local,ui.offset,p[Clock]);
                }
                if(ui.page==Preferences)settings(ui);
                if(ui.page==About){
                    text("PHOSPHOR",320,102,5,1,true);
                    text("VER. 0.2",320,152,2,.85,true);
                    text("(C) 1982 IROKNEE",320,210,2,.9,true);
                    text("ALL RIGHTS RESERVED",320,235,2,.85,true);
                }
            }
            text(title,30,24,3,1,false,lake::ink,2);
            auto now=format(local,p[Clock]?"%H:%M":"%I:%M %p");
            text(now,610-int(now.size())*12,30,2);
            box(30,60,580,2,.55);
        }
        if(p[Tone])for(auto& pixel:pixels){
            double strength=((pixel>>8)&255)/255.;
            pixel=lake::mix(0,phosphor(p[Tone]),strength);
        }
        if(glow&&p[Glow])bloom();
        if(scan&&p[Scan])for(int y=1;y<lake::H;y+=2)box(0,y,lake::W,1,.14,p[Tone]?0:lake::bg);
    }
};
}
