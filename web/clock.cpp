#include "../effects.hpp"
#include <emscripten.h>

namespace {
lake::Frame frame;
effects::Layer animation;
std::array<uint32_t,lake::W*lake::H> rgba;
}

extern "C" EMSCRIPTEN_KEEPALIVE const uint32_t* pixels(){
    return rgba.data();
}

extern "C" EMSCRIPTEN_KEEPALIVE int render(int scene,int preview,int sky,int military,
                                           double seconds,bool moving,bool changed){
    auto now=std::time(nullptr);
    auto local=lake::sceneTime(*std::localtime(&now),preview);
    auto air=effects::conditions({},now,sky);
    static std::time_t minute=-1;
    if(changed||now/60!=minute){
        minute=now/60;
        frame.moving=moving;
        frame.draw(local,true,true,military,-1,air.cover,scene);
    }
    effects::Activity activity(scene,seconds,790,seconds<21?seconds:-1);
    auto source=animation.compose(frame,air,seconds,lake::ink,true,sky,activity);
    // Convert the display's XRGB words to little-endian canvas RGBA.
    for(size_t i=0;i<rgba.size();++i){
        auto c=source[i];
        rgba[i]=0xff000000u|((c&255)<<16)|(c&0xff00)|((c>>16)&255);
    }
    return air.interval()?std::min(activity.interval(),air.interval()):activity.interval();
}
