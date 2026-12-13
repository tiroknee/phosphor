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
    std::tm day{};
    day.tm_year=126;day.tm_mon=11;day.tm_mday=31;day.tm_hour=21;
    day=dayAt(day,0);
    day.tm_hour=21;
    assert(dayAt(day,1).tm_year==127);
    Screen frame;
    ui=UI{};
    for(Page page:{Lake,Menu,Weather,Today,Preferences,About}){
        ui.page=page;
        frame.render(day,ui);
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
    for(int i=0;i<Count;i++)ui.prefs.change(i,1);
    ui.page=Weather;
    frame.render(day,ui);
    ui.page=Today;
    ui.offset=-2;
    frame.render(day,ui);
}
