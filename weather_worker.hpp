#pragma once
#include "health.hpp"
#include "lakeside.hpp"
#include <SDL3/SDL.h>

namespace lakeside {
// Only the child performs DNS, HTTPS and JSON parsing. Poll from the SDL thread.
class WeatherWorker {
    fs::path folder;
    SDL_Process* process=nullptr;
    uint64_t next=0,started=0;
    bool changing=false;
    void stop(){
        if(process){
            SDL_KillProcess(process,true);
            SDL_DestroyProcess(process);
            process=nullptr;
        }
    }
    void reload(UI& ui){
        auto report=meteo::load(folder);
        if(!report.zone.empty()&&report.zone!=ui.report.zone){
            setenv("TZ",report.zone.c_str(),1);
            tzset();
        }
        ui.report=report;
    }
public:
    explicit WeatherWorker(UI& ui):folder(preferences().parent_path()){
        if(!folder.empty())reload(ui);
    }
    ~WeatherWorker(){stop();}
    bool poll(UI& ui,uint64_t now){
        if(folder.empty())return false;
        if(process){
            int status=-1;
            if(!SDL_WaitProcess(process,false,&status)){
                if(now-started<25000)return false;
                stop();
                status=-1;
            }else{
                SDL_DestroyProcess(process);
                process=nullptr;
            }
            auto previous=ui.report.location;
            reload(ui);
            ui.fetching=false;
            ui.failed=status!=0;
            if(changing)ui.notice=!ui.failed?"LOCATION SAVED":
                previous!=ui.report.location?"CITY SAVED / WEATHER OFFLINE":"CHECK ZIP OR CONNECTION";
            health::record(ui.failed?"weather_error":"weather_ok",status);
            SDL_Log("Weather %s",ui.failed?"unavailable":"updated");
            next=now+(ui.failed?300000:1800000);
            return true;
        }
        changing=!ui.request.empty();
        if(!changing&&(now<next||ui.report.city.empty()))return false;
        auto script=(fs::path(SDL_GetBasePath())/".."/"weather.py").string();
        const char* args[]={"python3",script.c_str(),changing?"--location":nullptr,ui.request.c_str(),nullptr};
        process=SDL_CreateProcess(args,false);
        ui.request.clear();
        started=now;
        ui.fetching=process!=nullptr;
        if(!process){
            health::record("weather_spawn_error");
            next=now+300000;ui.failed=true;
            if(changing)ui.notice="WEATHER HELPER UNAVAILABLE";
        }
        return true;
    }
};
}
