#include "lakeside.hpp"
#pragma once
#include "effects.hpp"
#include <cassert>
#include <fstream>

inline void testEffects(){
    using namespace effects;
    meteo::Report r;
    r.stamp=1000;r.code=61;r.wind=18;r.direction=270;
    assert(conditions(r,1100,0).sky==Rain&&conditions(r,1100,0).wind>0);
    assert(conditions(r,8201,0).sky==Clear);
    for(auto code:{51,56,65,67,80}){r.code=code;assert(conditions(r,1100,0).sky==Rain);}
    r.code=73;assert(conditions(r,1100,0).sky==Snow);
    r.code=95;assert(conditions(r,1100,0).sky==Storm);
    r.code=3;assert(conditions(r,1100,0).sky==Clouds);
    r.code=45;assert(conditions(r,1100,0).sky==Fog);
    r.code=0;assert(conditions(r,1100,0).sky==Clear);
    lake::Frame base;
    std::tm d{};
    d.tm_year=126;d.tm_mon=11;d.tm_mday=12;d.tm_wday=6;d.tm_hour=21;d.tm_min=36;
    Layer layer;
    for(int i=1;i<=6;++i){
        auto a=conditions(r,1100,i);
        base.draw(d,true,true,false,21,a.cover);
        auto p=layer.compose(base,a,1.65,lake::ink,true,0);
        std::vector<lake::Color> first(p,p+lake::W*lake::H);
        for(int j=0;j<lake::W*lake::H;++j)
            if(base.foreground[j])assert(first[j]==base.pixels[j]);
        auto next=layer.compose(base,a,3.75,lake::ink,true,0);
        assert(std::equal(first.begin(),first.end(),next)==(i==6));
        if(i==6)assert(first==base.pixels);
        std::ofstream out("build/sky-"+std::to_string(i)+".ppm",std::ios::binary);
        out<<"P6\n640 360\n255\n";
        for(auto pixel:first)for(int shift:{16,8,0})out.put(char(pixel>>shift));
        assert(out.good());
    }
    // Weather previews must not cover or replace the actual conditions.
    lakeside::UI ui;
    ui.report.stamp=1000;
    ui.report.celsius=5.4;
    ui.report.code=61;
    lakeside::Screen clock;
    assert(lakeside::reading(5.4,false)=="42"&&lakeside::reading(5.4,true)=="5");
    assert(lakeside::reading(-10,true)=="-10");
    clock.render(d,ui,true,true,false,0,8201);
    assert(clock.pixels==base.pixels);
    clock.render(d,ui,true,true,false,0,1100);
    assert(clock.pixels!=base.pixels);
    for(int i=1;i<=6;i++){
        auto p=layer.compose(clock,conditions(r,1100,i),1.65,lake::ink,true,i);
        for(int y=305;y<346;y++)for(int x=465;x<617;x++)
            assert(p[y*lake::W+x]==clock.pixels[y*lake::W+x]);
    }
    std::ofstream image("build/clock-weather.ppm",std::ios::binary);
    image<<"P6\n640 360\n255\n";
    for(auto pixel:clock.pixels)for(int shift:{16,8,0})image.put(char(pixel>>shift));
}

inline void testLiving(){
    using namespace effects;
    using namespace lakeside;
    assert(Activity{}.interval()==0);
    assert(Activity(lake::Lake,21,4,2.6).jumping());
    assert(!Activity(lake::Lake,21,4,5).jumping());
    assert(!Activity(lake::Seattle,21,4,2.6).jumping());
    int jumps=0,flocks=0;
    for(int s=0;s<1000;s++){
        Activity a(lake::Lake,s,127);
        jumps+=a.jumping();
        flocks+=a.flock();
    }
    assert(jumps>=24&&jumps<=30&&flocks>200&&flocks<300);
    Screen base;
    Layer layer;
    UI ui;
    ui.report.stamp=1000;
    ui.prefs.value[NextEvent]=1;
    ui.agenda.stamp=1000;
    ui.agenda.days["19700101"].push_back({60,3600,7200,"TEST APPOINTMENT"});
    std::tm d{};d.tm_hour=11;d.tm_mday=1;
    base.moving=true;
    constexpr int size=lake::W*lake::H;
    for(int scene:{lake::Lake,lake::Canyon,lake::Seattle}){
        ui.prefs.value[Backdrop]=scene;
        base.render(d,ui,true,true,false,0,1100);
        auto capture=[&](Activity a){
            auto p=layer.compose(base,{},2,lake::ink,true,0,a);
            for(int i=0;i<size;i++)if(base.foreground[i])assert(p[i]==base.pixels[i]);
            return std::vector<lake::Color>(p,p+size);
        };
        Activity a(scene,42,9,2.58);
        auto frame=capture(a);
        a.birds.age=-1;
        auto noBirds=capture(a);
        assert(frame!=noBirds);
        a.fish.age=-1;
        assert((noBirds!=capture(a))==(scene==lake::Lake));
        auto later=capture(Activity(scene,53,9,9));
        assert(frame!=later);
        assert(frame==capture(Activity(scene,42,9,2.58)));
        if(scene==lake::Seattle){
            assert(!base.windows.empty());
            assert(!std::equal(frame.begin()+270*640,frame.end(),later.begin()+270*640));
        }
        for(double t:{0.,.4,1.2,2.,3.2,4.4,6.5,16.,20.9}){
            Activity sample(scene,t,91,t);
            auto p=layer.compose(base,conditions({},1100,4),t,phosphor(1),false,0,sample);
            for(int i=0;i<size;i++)if(base.foreground[i])assert(p[i]==base.pixels[i]);
        }
    }
}
