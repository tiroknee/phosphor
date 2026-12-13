#pragma once
#include "lakeside.hpp"
#include <cassert>

inline void testUI(){
    using namespace lakeside;
    UI ui;
    ui.press(' ',1000);
    assert(ui.page==Menu);
    ui.press(Left,1000);
    assert(ui.pick==3);
    ui.press(Enter,1000);
    assert(ui.page==About);
    ui.press(Escape,1000);
    assert(ui.page==Menu);
    for(char ch:string("TODAY"))ui.press(ch,1000);
    ui.press(Enter,1000);
    assert(ui.page==Today);
    ui.press(Left,1000);
    assert(ui.offset==-1);
    ui.press('T',1000);
    assert(!ui.offset);
    ui.press(Escape,1000);
    ui.press(Right,1000);
    ui.press(Enter,1000);
    assert(ui.page==Preferences);
    assert(ui.press(Enter,2000)&&ui.prefs[Units]);
    assert(temperature(48,true)=="9"&&temperature(48,false)=="48");
    assert(!ui.expire(121999)&&ui.expire(122000)&&ui.page==Lake);
    ui.press(' ',123000);
    ui.press(Escape,123001);
    assert(ui.page==Lake);
    for(int i=0;i<Count;++i){
        auto start=ui.prefs[i];
        for(int j=0;j<Settings::choices[i];++j)ui.prefs.change(i,1);
        assert(ui.prefs[i]==start);
    }
    ui.prefs.value[Brightness]=0;
    assert(ui.level(false)==0);
    ui.press(' ',123100);
    assert(ui.level(false)>0);
    auto file=fs::path("build/test-preferences/settings");
    assert(ui.prefs.save(file));
    Settings restored;
    assert(restored.load(file)&&restored.value==ui.prefs.value);
    std::ofstream(file)<<"PHOSPHOR1 0 999";
    assert(!restored.load(file)&&restored.value==ui.prefs.value);
    std::ofstream(file)<<"PHOSPHOR1 1 2 0 1 1 8 1 1 2";
    restored.value[NextEvent]=1;
    assert(restored.load(file)&&restored[Tone]==2&&restored[Brightness]==8&&!restored[NextEvent]);
    assert(restored[MotionOn]==2);
    std::ofstream(file)<<"PHOSPHOR2 0 1 0 1 1 10 0 1 2 1";
    assert(restored.load(file)&&!restored[MotionOn]&&restored[NextEvent]);
    restored.change(MotionOn,1);
    assert(restored.save(file)&&restored.load(file)&&restored.label(MotionOn)=="DIM");
    assert(restored.save(file)&&restored.load(file)&&restored[NextEvent]);
    std::tm day{};
    day.tm_year=126;day.tm_mon=11;day.tm_mday=31;day.tm_hour=21;
    day=dayAt(day,0);
    day.tm_hour=12;
    assert(dayAt(day,1).tm_year==127);
    Screen frame;
    ui=UI{};
    std::istringstream sample("AGENDA2 1798747200 SYSTEM 20261224 20270201\n"
        "20261231 -1 0 0 NEW YEARS EVE\n20261231 570 1798738200 1798740000 COFFEE\n"
        "20261231 840 1798754400 1798758000 APPLE II CLUB\n20261231 1140 1798772400 1798776000 DINNER WITH FRIENDS\n");
    assert(ui.agenda.load(sample,""));
    std::istringstream invalid("AGENDA2 1798747200 SYSTEM 20261224 20270201\n20261231 1555 0 0 BAD\n");
    assert(!ui.agenda.load(invalid,""));
    assert(ui.agenda.days.at("20261231").size()==4);
    assert(ui.agenda.upcoming(1798747200)->minute==840);
    assert(ui.agenda.upcoming(1798754400)->minute==1140);
    assert(!ui.agenda.upcoming(1798772400));
    auto& events=ui.agenda.days.at("20261231");
    assert(!events[0].finished(1798747200)&&events[1].finished(1798747200));
    assert(!events[2].finished(1798757999)&&events[2].finished(1798758000));
    for(Page page:{Lake,Menu,Weather,Today,Preferences,About}){
        ui.page=page;
        frame.render(day,ui,true,true,false,0,1798747200);
        if(page==Lake){
            lake::Frame original;
            original.draw(day);
            assert(original.pixels==frame.pixels);
        }
        std::ofstream out("build/page-"+to_string(page)+".ppm",std::ios::binary);
        out<<"P6\n640 360\n255\n";
        for(auto p:frame.pixels)for(int shift:{16,8,0})out.put(char(p>>shift));
        assert(out.good());
    }
    ui.page=Lake;
    frame.render(day,ui,true,true,false,0,1798747200);
    auto normal=frame.pixels;
    ui.prefs.change(NextEvent,1);
    frame.render(day,ui,true,true,false,0,1798747200);
    assert(normal!=frame.pixels);
    std::ofstream clockPreview("build/appointment.ppm",std::ios::binary);
    clockPreview<<"P6\n640 360\n255\n";
    for(auto p:frame.pixels)for(int shift:{16,8,0})clockPreview.put(char(p>>shift));
    frame.render(day,ui,true,true,false,0,1798748400);
    assert(normal==frame.pixels);
    ui.page=Today;
    ui.press('R',1500);
    assert(ui.refreshAgenda);
    ui.refreshAgenda=false;
    ui.agenda.updating=true;
    ui.press('R',1600);
    assert(!ui.refreshAgenda);
    ui.agenda.updating=false;
    ui.press(Down,2000);ui.press(Down,2100);
    frame.render(day,ui);
    assert(ui.scroll==1);
    ui.press(Right,2200);
    assert(!ui.scroll&&ui.offset==1);
    ui.press('T',2300);
    assert(!ui.offset);
    for(int i=0;i<Count;i++)ui.prefs.change(i,1);
    ui.page=Weather;
    frame.render(day,ui);
    ui.page=Today;
    ui.offset=-2;
    frame.render(day,ui);
}
