#pragma once
#include "lakeside.hpp"
#include <cassert>

inline void testControls(){
    using namespace lakeside;
    UI ui;
    Screen frame;
    auto file=fs::path("build/test-preferences/controls");
    fs::create_directories(file.parent_path());
    std::ofstream(file)<<"PHOSPHOR7 1 0 0 1 1 8 2 1 2 1 2 1 0 0 22 7 0";
    assert(ui.prefs.load(file)&&ui.prefs[Backdrop]==lake::Seattle&&!ui.prefs[Animation]);
    assert(!ui.prefs[HideTitles]&&!ui.prefs[PixelShift]);
    std::ofstream(file)<<"PHOSPHOR8 1 0 0 1 1 8 2 1 2 1 2 1 0 0 22 7 0 0 1";
    assert(ui.prefs.load(file)&&ui.prefs[PixelShift]&&ui.prefs.label(Reminder)=="5 MIN");
    std::tm day{};
    day.tm_year=126;day.tm_mon=11;day.tm_mday=31;day.tm_hour=12;
    day=dayAt(day,0);
    constexpr std::time_t now=1798747200;
    auto preview=[&](string name){
        frame.render(day,ui,true,true,false,0,now);
        std::ofstream out("build/"+name+".ppm",std::ios::binary);
        out<<"P6\n640 360\n255\n";
        for(auto p:frame.pixels)for(int shift:{16,8,0})out.put(char(p>>shift));
    };
    ui.press(' ',1);ui.press(Tab,2);
    assert(ui.shortcuts);
    preview("clock-keys");
    ui.press(Escape,3);
    assert(!ui.shortcuts&&ui.page==Menu);
    for(char c:string("SETTINGS"))ui.press(c,5);
    ui.press(Enter,6);
    assert(ui.page==Preferences&&ui.row==Units);
    for(int item:settingOrder){
        assert(ui.row==item);
        ui.press(Down,7);
    }
    ui.press(Tab,8);assert(ui.row==Backdrop);
    ui.press(Tab,9);assert(ui.row==MotionOn);
    ui.press(Tab,10);assert(ui.row==Units);
    ui.press('3',11);
    for(int i=0;i<4;i++)ui.press(Down,12);
    assert(ui.row==Reminder);
    preview("reminder-settings");
    for(auto label:{"10 MIN","15 MIN","30 MIN","OFF","1 MIN","5 MIN"}){
        assert(ui.press(Right,12)&&ui.prefs.label(Reminder)==label);
        Settings saved;
        assert(ui.prefs.save(file)&&saved.load(file)&&saved.value==ui.prefs.value);
    }
    assert(ui.press(Left,12)&&ui.prefs.label(Reminder)=="1 MIN");
    ui.press(Down,12);
    assert(ui.row==HideTitles&&ui.press(Enter,13)&&ui.prefs[HideTitles]);
    ui.report.city="EXAMPLE";
    std::istringstream sample("AGENDA2 1798747200 SYSTEM 20261224 20270201\n"
        "20261231 840 1798754400 1798758000 ABCDEFGHIJKLMNOPQRSTUVWXYZ12\n");
    assert(ui.agenda.load(sample,""));
    preview("system");
    for(auto page:{Today,Lake}){
        ui.page=page;
        auto& event=ui.agenda.days.at("20261231")[0];
        assert(ui.appointmentTitle(event)=="BUSY");
        preview(page==Today?"busy":"busy-clock");
        auto hidden=frame.pixels;
        event.title="DIFFERENT";
        frame.render(day,ui,true,true,false,0,now);
        assert(hidden==frame.pixels);
        ui.prefs.change(HideTitles,1);
        frame.render(day,ui,true,true,false,0,now);
        assert(hidden!=frame.pixels);
        event.title="ABCDEFGHIJKLMNOPQRSTUVWXYZ12";
        ui.prefs.change(HideTitles,1);
    }
    ui.page=Preferences;
    ui.press(Down,14);
    auto before=ui.prefs.value;
    assert(ui.row==Restore&&!ui.press(Enter,15)&&ui.confirmReset);
    preview("reset");
    assert(!ui.press(Enter,16)&&ui.confirmReset);
    assert(!ui.press(Escape,17)&&!ui.confirmReset&&ui.prefs.value==before);
    ui.press(Enter,18);
    assert(ui.expire(120019)&&!ui.confirmReset&&ui.prefs.value==before);
    ui.page=Preferences;ui.row=Restore;
    ui.press(Enter,120020);
    assert(ui.press('Y',120021)&&ui.resetDone&&!ui.confirmReset);
    Settings defaults;
    defaults.value[HideTitles]=1;
    assert(ui.prefs.value==defaults.value&&ui.report.city=="EXAMPLE"&&ui.agenda.connected);
    assert(ui.prefs.save(file)&&ui.prefs.load(file)&&ui.prefs.value==defaults.value);

    ui.page=Lake;
    ui.prefs.value[HideTitles]=0;
    ui.prefs.value[PixelShift]=ui.prefs.value[NextEvent]=1;
    ui.report.code=95;ui.report.celsius=-120;
    auto prev=lake::clockShift(now-300);
    for(int step=0;step<16;step++){
        auto stamp=now+step*300;
        ui.report.stamp=ui.agenda.stamp=stamp;
        frame.render(day,ui,false,false,false,0,stamp);
        auto p=frame.shift;
        assert(std::abs(prev.x-p.x)+std::abs(prev.y-p.y)==1);
        assert(std::abs(p.x)<=2&&std::abs(p.y)<=2);
        assert(frame.foreground[(328+p.y)*640+44+p.x]);
        for(int i=0;i<640*360;i++)if(frame.foreground[i]){
            int x=i%640,y=i/640;
            assert(x>=10&&x<630&&y>=10&&y<350);
        }
        prev=p;
    }
}
