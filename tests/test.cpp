#include "test_controller.hpp"
#include "test_rescue.hpp"
#include "test_controls.hpp"
#include "test_scenery.hpp"
#include "test_effects.hpp"
#include "test_weather.hpp"
#include "test_ui.hpp"
#include "motion.hpp"
#include "lake.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
int main(){
    testController();testUI();testRescue();testControls();testScenery();
    testWeather();
    testEffects();testLiving();
    lake::Frame f;
    Wake wake;
    assert(!wake.dim(299999,300000,Signal::idle,false));
    assert(wake.dim(300000,300000,Signal::idle,false));
    assert(!wake.dim(300001,300000,Signal::active,false));
    assert(!wake.dim(600001,300000,Signal::idle,true));
    assert(!wake.dim(900001,300000,Signal::missing,false));
    auto previous=lake::sunAt(6);
    for(int m=360;m<=1080;++m){
        auto sun=lake::sunAt(m/60.);
        assert(sun.x>=previous.x && sun.x-previous.x<0.68);
        assert(std::abs(sun.y-previous.y)<0.9);
        assert(m<=720 ? sun.y<=previous.y : sun.y>=previous.y);
        assert(sun.y-sun.radius>=0);
        previous=sun;
    }
    // The disk crosses a digit at 09:00 and 15:00, behind the green strokes.
    for(int hour:{9,15}){
        auto sun=lake::sunAt(hour);
        assert(sun.y>51 && sun.y<142);
        std::tm t{};
        t.tm_hour=hour;
        f.draw(t,false,false);
        int strokes=0,visible=0;
        for(int y=52;y<=74;++y)for(int x=int(sun.x)-11;x<=int(sun.x)+11;++x){
            auto pixel=f.pixels[y*lake::W+x];
            strokes+=pixel==lake::ink;
            visible+=pixel==sun.tint;
        }
        assert(strokes>0 && visible>0);
    }
    // The star field and lake stay fixed through the moonless night.
    lake::Frame evening,midnight;
    evening.landscape(21);
    midnight.landscape(0);
    assert(evening.pixels==midnight.pixels);
    std::tm d{};
    d.tm_year=126; d.tm_mon=11; d.tm_mday=12; d.tm_wday=6;
    d.tm_hour=14; d.tm_min=37;
    const int expected[]={14,6,9,12,15,18,23};
    for(int key=0;key<=6;++key){
        const auto t=lake::sceneTime(d,key);
        assert(t.tm_hour==expected[key]&&t.tm_min==(key?0:37));
        assert(t.tm_mday==d.tm_mday);
    }
    d.tm_min=0;
    for(int h:{6,7,9,12,15,17,18,23}){
        d.tm_hour=h;
        f.draw(d);
        if(h==12)assert(f.pixels[22*lake::W+320]==0xffffff);
        auto copy=f.pixels;
        f.draw(d);
        assert(copy==f.pixels);
        std::ofstream out("build/"+std::to_string(h)+".ppm",std::ios::binary);
        out<<"P6\n640 360\n255\n";
        for(auto p:copy) for(int shift:{16,8,0})out.put(char(p>>shift));
        assert(out.good());
    }
    std::cout<<"Eight scenes and 721 daylight positions passed\n";
}
