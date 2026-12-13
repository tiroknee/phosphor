#pragma once
#include "health.hpp"
#include <SDL3/SDL.h>
#ifdef PHOSPHOR_DRM
#include <xf86drmMode.h>
#include <cstring>
#endif

// Borrow SDL's DRM master descriptor. Never open a second DRM master or
// choose between multiple active displays on the user's behalf.
class DisplayPower {
    bool asleep=false;
#ifdef PHOSPHOR_DRM
    int fd=-1;
    uint32_t connector=0,property=0;
    void discover(SDL_Window* window){
        fd=int(SDL_GetNumberProperty(SDL_GetWindowProperties(window),
                                    SDL_PROP_WINDOW_KMSDRM_DRM_FD_NUMBER,-1));
        if(fd<0)return;
        auto resources=drmModeGetResources(fd);
        if(!resources)return;
        int active=0;
        for(int i=0;i<resources->count_connectors;++i){
            auto out=drmModeGetConnectorCurrent(fd,resources->connectors[i]);
            if(!out)continue;
            if(out->connection==DRM_MODE_CONNECTED&&out->encoder_id){
                ++active;
                if(out->connector_type==DRM_MODE_CONNECTOR_HDMIA){
                    for(int j=0;j<out->count_props;++j){
                        auto prop=drmModeGetProperty(fd,out->props[j]);
                        if(!prop)continue;
                        if(std::strcmp(prop->name,"DPMS")==0){
                            connector=out->connector_id;
                            property=prop->prop_id;
                        }
                        drmModeFreeProperty(prop);
                    }
                }
            }
            drmModeFreeConnector(out);
        }
        drmModeFreeResources(resources);
        if(active!=1)property=0;
    }
#endif
public:
    explicit DisplayPower(SDL_Window* window){
#ifdef PHOSPHOR_DRM
        discover(window);
        SDL_Log("HDMI standby %s",property?"available":"unavailable, using dim");
#else
        (void)window;
#endif
    }
    bool sleep(bool requested){
        if(requested==asleep)return asleep;
#ifdef PHOSPHOR_DRM
        if(!property)return false;
        if(drmModeConnectorSetProperty(fd,connector,property,
              requested?DRM_MODE_DPMS_OFF:DRM_MODE_DPMS_ON)!=0){
            if(requested){
                health::record("standby_error");
                SDL_Log("HDMI standby failed, using dim");
                property=0;
            }else{
                health::record("wake_error");
                SDL_Log("HDMI wake failed");
            }
            return asleep;
        }
        asleep=requested;
        SDL_Log("HDMI %s",asleep?"off":"on");
#endif
        return asleep;
    }
    ~DisplayPower(){sleep(false);}
};
