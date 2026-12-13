#pragma once
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <stdexcept>
#ifdef PHOSPHOR_SYSTEMD
#include <systemd/sd-daemon.h>
#endif

namespace health {
// Only fixed event names and numeric measurements enter the persistent log.
// Keep exception text, user input and helper output in the journal.
inline void record(const char* event,long value=0){
    auto dir=std::getenv("STATE_DIRECTORY");
    if(!dir||!std::getenv("PHOSPHOR_MONITOR"))return;
    auto now=std::time(nullptr);
    auto path=std::string(dir)+"/events-"+std::to_string(now/86400)+".log";
    auto f=std::fopen(path.c_str(),"a");
    if(!f){std::perror("PHOSPHOR event log");return;}
    std::fprintf(f,"%lld %s %ld\n",(long long)now,event,value);
    if(std::fclose(f))std::perror("PHOSPHOR event write");
}

class Watchdog {
    unsigned long long period=0,next=0;
public:
    Watchdog(){
#ifdef PHOSPHOR_SYSTEMD
        uint64_t us=0;
        if(sd_watchdog_enabled(1,&us)>0)period=us/3000;
#else
        if(std::getenv("WATCHDOG_USEC"))
            throw std::runtime_error("Rebuild PHOSPHOR with libsystemd-dev");
#endif
    }
    void tick(unsigned long long now){
#ifdef PHOSPHOR_SYSTEMD
        if(period&&now>=next){
            if(sd_notify(0,"WATCHDOG=1")<=0)record("notify_error");
            next=now+period;
        }
#else
        (void)now;
#endif
    }
};
}
