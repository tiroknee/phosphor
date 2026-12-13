#pragma once
#include "health.hpp"
#include "lakeside.hpp"
#include <SDL3/SDL.h>

namespace lakeside {
class AgendaWorker {
    fs::path folder=preferences().parent_path();
    SDL_Process* process=nullptr;
    fs::file_time_type revision{};
    string zone;
    uint64_t check=0,next=0,started=0;
    void stop(){
        if(!process)return;
        SDL_KillProcess(process,true);
        SDL_DestroyProcess(process);
        process=nullptr;
    }
    bool reload(UI& ui){
        std::ifstream in(folder/"agenda");
        return ui.agenda.load(in,zone);
    }
public:
    ~AgendaWorker(){stop();}
    bool poll(UI& ui,uint64_t now){
        if(folder.empty()||(now<check&&!ui.refreshAgenda))return false;
        bool requested=ui.refreshAgenda;
        ui.refreshAgenda=false;
        check=now+2000;
        std::error_code ec;
        auto current=fs::last_write_time(folder/"google.ical",ec);
        if(ec){
            if(!ui.agenda.connected)return false;
            stop();
            ui.agenda={};
            return true;
        }
        bool changed=!ui.agenda.connected||current!=revision||zone!=ui.report.zone;
        if(changed){
            stop();
            zone=ui.report.zone;
            revision=current;
            ui.agenda={};
            ui.agenda.connected=true;
            next=reload(ui)&&std::abs(std::time(nullptr)-ui.agenda.stamp)<600?
                 now+uint64_t(std::max<long long>(1,600-(std::time(nullptr)-ui.agenda.stamp)))*1000:now;
        }
        if(process){
            int status=-1;
            if(!SDL_WaitProcess(process,false,&status)){
                if(now-started<45000)return false;
                stop();
                status=-1;
            }else{
                SDL_DestroyProcess(process);
                process=nullptr;
            }
            ui.agenda.updating=false;
            ui.agenda.failed=status!=0||!reload(ui);
            health::record(ui.agenda.failed?"calendar_error":"calendar_ok",status);
            next=now+(ui.agenda.failed?300000:600000);
            return true;
        }
        if(!requested&&now<next)return changed;
        fs::path base(SDL_GetBasePath());
        auto python=(base/"calendar-env/bin/python").string();
        auto script=(base/"../agenda.py").string();
        const char* args[]={python.c_str(),"-B",script.c_str(),nullptr};
        process=SDL_CreateProcess(args,false);
        ui.agenda.updating=process!=nullptr;
        started=now;
        if(!process){
            health::record("calendar_spawn_error");
            ui.agenda.failed=true;
            next=now+300000;
        }
        return true;
    }
};
}
