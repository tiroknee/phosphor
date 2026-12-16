// Measure the shared renderer in a Linux guest, excluding SDL and display I/O.
#include "controller.hpp"
#include <chrono>
#include <iostream>
#include <sys/resource.h>

int main(){
    using Clock=std::chrono::steady_clock;
    runtime::Controller app(790);
    app.ui.prefs.value[lakeside::Backdrop]=lake::Lake;
    app.ui.prefs.value[lakeside::Animation]=1;
    app.press('3',0);
    uint64_t now=0;
    for(int sky:{6,4}){
        app.setSky(sky);
        int frames=0;
        double total=0,slowest=0;
        auto end=now+60000;
        while(now<end){
            auto start=Clock::now();
            app.advance(now);
            auto view=app.render(now,1798747200+now/1000);
            double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            if(!view.pixels)return 1;
            if(view.updated){
                ++frames;
                total+=ms;
                slowest=std::max(slowest,ms);
            }
            now+=app.delay(now);
        }
        if(frames<2)return 1;
        rusage usage{};
        if(getrusage(RUSAGE_SELF,&usage))return 1;
        std::cout<<effects::labels[sky]<<" 60 simulated seconds, "<<frames
                 <<" redraws, mean "<<total/frames<<" ms, max "<<slowest
                 <<" ms, peak RSS "<<usage.ru_maxrss<<" KiB"<<std::endl;
    }
}
