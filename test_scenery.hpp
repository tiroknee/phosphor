#pragma once
#include "lakeside.hpp"
#include <cassert>

inline void testScenery(){
    using namespace lakeside;
    // US Naval Observatory, primary phases in December 2026 (UTC).
    assert(std::abs(lake::lunarAngle(1796777520))<.03);
    assert(std::abs(lake::lunarAngle(1797486120)-1.5708)<.03);
    assert(std::abs(std::abs(lake::lunarAngle(1798075680))-3.14159)<.03);
    assert(std::abs(lake::lunarAngle(1798657140)+1.5708)<.03);
    UI ui;
    assert(ui.prefs.label(Backdrop)=="LAKE");
    ui.prefs.value[NightLevel]=3;
    assert(ui.level(false,21)==255&&ui.level(false,22)==76);
    assert(ui.level(false,6)==76&&ui.level(false,7)==255);
    assert(ui.level(true,23)==19);
    ui.prefs.value[NightStart]=7;
    assert(ui.level(false,7)==255);
    ui.prefs.value[NightStart]=3;
    assert(ui.level(false,4)==76&&ui.level(false,2)==255);
    ui.page=Menu;
    assert(ui.level(false,4)==255);
    ui.page=Lake;
    ui.press('P',10);
    assert(ui.scene(0)==lake::Canyon);
    ui.press('P',11);
    assert(ui.scene(0)==lake::Seattle);
    ui.press('P',12);
    assert(ui.scene(0)==lake::Lake);
    ui.press('M',20);
    assert(ui.moonPreview);
    ui.press('0',30);
    assert(!ui.moonPreview&&ui.scene(0)==lake::Lake);
    ui.prefs.value[Backdrop]=lake::Rotate;
    assert(ui.scene(299)==0&&ui.scene(300)==1&&ui.scene(600)==lake::Seattle&&ui.scene(900)==lake::Lake);
    auto file=fs::path("build/test-preferences/settings");
    std::ofstream(file)<<"PHOSPHOR3 1 2 0 1 1 8 1 1 2 1";
    assert(ui.prefs.load(file)&&ui.prefs[MotionOn]==1&&ui.prefs[NextEvent]);
    assert(!ui.prefs[Backdrop]&&!ui.prefs[Moon]&&!ui.prefs[NightLevel]);
    for(int schema:{4,5}){
        int value=0;
        for(int expected:{lake::Lake,lake::Lake,lake::Canyon,lake::Seattle,lake::Rotate,lake::Photos}){
            if(schema==4&&expected==lake::Seattle)continue;
            std::ofstream(file)<<"PHOSPHOR"<<schema<<" 0 0 0 1 1 10 2 1 2 1 "<<value++<<" 1 0 0 22 7";
            assert(ui.prefs.load(file)&&ui.prefs[Backdrop]==expected&&ui.prefs[NextEvent]);
            assert(ui.prefs.save(file)&&ui.prefs.load(file)&&ui.prefs[Backdrop]==expected);
        }
    }
    std::ofstream(file)<<"PHOSPHOR6 0 0 0 1 1 10 2 1 2 0 2 1 0 0 22 7";
    assert(ui.prefs.load(file)&&ui.prefs[Animation]&&ui.prefs[Backdrop]==lake::Seattle);
    ui.prefs.change(Animation,1);
    assert(ui.prefs.save(file)&&ui.prefs.load(file)&&!ui.prefs[Animation]);
    ui=UI{};
    Screen screen;
    std::tm day{};
    day.tm_year=126;day.tm_mon=11;day.tm_mday=12;day.tm_wday=6;day.tm_min=37;
    auto save=[&](string name){
        std::ofstream image("build/"+name+".ppm",std::ios::binary);
        image<<"P6\n640 360\n255\n";
        for(auto p:screen.pixels)for(int shift:{16,8,0})image.put(char(p>>shift));
    };
    ui.prefs.value[Moon]=1;
    for(int scene=0;scene<lake::Rotate;scene++){
        ui.prefs.value[Backdrop]=scene;
        for(int h:lake::previewHours){
            day.tm_hour=h;
            screen.render(day,ui,true,true,false,0,1797160000);
            assert(screen.rippleStart==(scene==lake::Lake?290:275));
            save("art-"+to_string(scene)+"-"+to_string(h));
            for(auto y:screen.skyline)assert(y>=0&&y<lake::H);
        }
    }
    ui.prefs.value[Backdrop]=lake::Photos;
    screen.render(day,ui,true,true,false,0,1797160000);
    auto fallback=screen.pixels;
    ui.prefs.value[Backdrop]=lake::Lake;
    screen.render(day,ui,true,true,false,0,1797160000);
    assert(screen.pixels==fallback);
    ui.prefs.value[Backdrop]=lake::Photos;
    ui.photo.assign(lake::W*lake::H,0xffffff);
    screen.render(day,ui,true,true,false,0,1797160000);
    assert(screen.pixels!=fallback);
    ui.page=Preferences;
    ui.row=Backdrop;
    screen.render(day,ui);
    save("settings-2");
}
