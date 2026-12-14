#pragma once
#include "lakeside.hpp"
#include <cassert>

inline void testWeather(){
    using namespace lakeside;
    // Render the four revised symbols with the same glow and scanlines as the Pi.
    Screen sheet;
    std::vector<std::vector<lake::Color>> unique;
    struct Icon {int code;bool day;const char* label;};
    const Icon icons[]={{2,true,"MIXED DAY"},{2,false,"MIXED NIGHT"},{95,true,"STORM"},{66,true,"ICE"},
                        {61,true,"RAIN"},{51,true,"DRIZZLE"},{71,true,"SNOW"},{45,true,"FOG"},
                        {3,true,"CLOUDY"},{0,true,"CLEAR DAY"},{0,false,"CLEAR NIGHT"}};
    for(int i=0;i<11;++i){
        Screen symbol;
        symbol.skyIcon(icons[i].code,icons[i].day);
        std::vector<lake::Color> crop;
        for(int y=0;y<lake::H;++y)for(int x=0;x<lake::W;++x){
            auto pixel=symbol.pixels[y*lake::W+x];
            if(x>=199&&x<264&&y>=79&&y<139){
                crop.push_back(pixel);
                if(i<4)sheet.pixels[(y-79+18)*lake::W+x-199+48+i*160]=pixel;
            }else assert(pixel==lake::bg);
        }
        assert(std::find(crop.begin(),crop.end(),lake::ink)!=crop.end());
        assert(std::find(unique.begin(),unique.end(),crop)==unique.end());
        unique.push_back(crop);
        if(i<4)sheet.text(icons[i].label,80+160*i,97,2,1,true);
    }
    for(int code:{56,57,66,67})assert(meteo::condition(code)=="ICE");
    sheet.bloom();
    std::ofstream preview("build/symbols.ppm",std::ios::binary);
    preview<<"P6\n640 132\n255\n";
    for(int y=0;y<132;y++){
        if(y%2)sheet.box(0,y,640,1,.14,lake::bg);
        for(int x=0;x<640;x++)for(int shift:{16,8,0})
            preview.put(char(sheet.pixels[y*640+x]>>shift));
    }
    assert(preview.good());
    std::tm day{};
    day.tm_year=126;day.tm_mon=2;day.tm_mday=20;day=dayAt(day,0);
    auto equator=meteo::solar(day,0,0,0);
    assert(std::abs(equator.rise-364)<4&&std::abs(equator.set-1092)<4);
    assert(equator.scene(equator.rise)==6&&equator.scene(equator.set)==18);
    assert(equator.scene((equator.rise+equator.set)/2.)==12);
    day.tm_mon=5;day=dayAt(day,0);
    auto summer=meteo::solar(day,40,-75,-240);
    auto standard=meteo::solar(day,40,-75,-300);
    assert(summer.rise==standard.rise+60&&summer.set==standard.set+60);
    assert(summer.set-summer.rise>840);
    auto polar=meteo::solar(day,89,0,0);
    assert(polar.rise==360&&polar.set==1080);
    auto dir=fs::path("build/test-weather");
    fs::create_directories(dir);
    string place="40.71 -74.01 America/New_York EXAMPLE";
    std::ofstream(dir/"location")<<place<<'\n';
    auto now=std::time(nullptr);
    std::ofstream out(dir/"forecast");
    out<<place<<'\n'<<now-900<<" 5.4 51 6.4 181\n";
    for(int i=0;i<4;++i)out<<format(dayAt(day,i),"%Y%m%d")<<" 63 8 2\n";
    out.close();
    auto r=meteo::load(dir);
    assert(r.hasData(now)&&!r.stale(now)&&r.stale(now+7200));
    assert(r.find(day)&&!r.find(dayAt(day,4)));
    UI ui;ui.report=r;ui.page=Weather;
    Screen frame;frame.render(day,ui);
    std::ofstream image("build/forecast.ppm",std::ios::binary);
    image<<"P6\n640 360\n255\n";
    for(auto p:frame.pixels)for(int shift:{16,8,0})image.put(char(p>>shift));
    ui.page=Preferences;ui.press(Up,1);assert(ui.row==Count);
    ui.press(Enter,2);ui.press('1',3);ui.press(Escape,4);
    assert(ui.page==Preferences&&!ui.editing&&ui.request.empty());
    ui.press(Enter,5);
    for(char c:string("00001"))ui.press(c,6);
    ui.press(Enter,7);assert(ui.request=="00001");
    std::ofstream(dir/"location")<<"39 -75 America/New_York OTHER\n";
    assert(!meteo::load(dir).hasData(now));
    std::ofstream(dir/"location")<<place<<'\n';
    std::ofstream(dir/"forecast")<<place<<"\n1234";
    auto partial=meteo::load(dir);
    assert(!partial.hasData(now)&&partial.city=="EXAMPLE");
}
