#pragma once
#include "health.hpp"
#include "lakeside.hpp"
#include <SDL3/SDL.h>

namespace lakeside {
// Drain one bounded RGB frame over a nonblocking pipe. Paths and photo data
// stay out of process arguments, logs and temporary files.
class PhotoWorker {
    SDL_Process* process=nullptr;
    uint64_t due=0,started=0;
    uint32_t index=0;
    int cadence=-1;
    size_t used=0;
    std::vector<unsigned char> data;
    void stop(){
        if(process){
            SDL_KillProcess(process,true);
            SDL_DestroyProcess(process);
            process=nullptr;
        }
    }
public:
    ~PhotoWorker(){stop();}
    bool busy()const{return process!=nullptr;}
    bool poll(UI& ui,uint64_t now,bool active){
        if(ui.prefs[Backdrop]!=lake::Photos){
            stop();
            due=index=0;
            ui.photo.clear();
            ui.photoMissing=false;
            return false;
        }
        if(cadence!=ui.prefs[Rotation]){
            cadence=ui.prefs[Rotation];
            due=0;
        }
        if(!process){
            if(!active||now<due)return false;
            fs::path root(SDL_GetBasePath());
            auto python=(root/"photo-env/bin/python").string();
            auto script=(root/"../photos.py").string();
            auto position=to_string(index);
            const char* args[]={python.c_str(),"-B",script.c_str(),position.c_str(),nullptr};
            process=SDL_CreateProcess(args,true);
            started=now;
            used=0;
            data.resize(4+lake::W*lake::H*3);
        }
        if(process&&now-started<20000){
            auto stream=SDL_GetProcessOutput(process);
            if(stream){
                while(used<data.size()){
                    auto count=SDL_ReadIO(stream,data.data()+used,data.size()-used);
                    if(!count)break;
                    used+=count;
                }
                if(used==data.size()){
                    index=0;
                    for(int i=0;i<4;i++)index=(index<<8)|data[i];
                    ui.photo.resize(lake::W*lake::H);
                    size_t i=4;
                    for(auto& pixel:ui.photo){
                        pixel=(data[i]<<16)|(data[i+1]<<8)|data[i+2];
                        i+=3;
                    }
                    ui.photoMissing=false;
                    due=now+ui.prefs.rotationMs();
                    stop();
                    return true;
                }
                if(SDL_GetIOStatus(stream)==SDL_IO_STATUS_NOT_READY)return false;
            }
        }
        health::record(!process?"photo_spawn_error":now-started>=20000?"photo_timeout":"photo_unavailable");
        stop();
        ui.photo.clear();
        ui.photoMissing=true;
        due=now+30000;
        return true;
    }
};
}
