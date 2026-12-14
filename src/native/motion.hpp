#pragma once
#include <cstdint>
#include <cstdio>
#ifdef __linux__
#include <linux/gpio.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#endif

enum class Signal {missing, idle, active};

struct Wake {
    uint64_t last=0;
    bool dim(uint64_t now,uint64_t timeout,Signal sensor,bool key){
        if(key||sensor!=Signal::idle)last=now;
        return now-last>=timeout;
    }
};

class Motion {
#ifdef __linux__
    int fd=-1;
#endif
public:
    Motion(int pin,bool low){
#ifdef __linux__
        if(pin<0)return;
        int chip=open("/dev/gpiochip0",O_RDONLY|O_CLOEXEC);
        if(chip<0){perror("gpiochip0");return;}
        gpio_v2_line_request req{};
        req.offsets[0]=pin;
        req.num_lines=1;
        req.config.flags=GPIO_V2_LINE_FLAG_INPUT;
        if(low)req.config.flags|=GPIO_V2_LINE_FLAG_ACTIVE_LOW;
        snprintf(req.consumer,sizeof req.consumer,"phosphor");
        if(ioctl(chip,GPIO_V2_GET_LINE_IOCTL,&req)<0)perror("GPIO input");
        else fd=req.fd;
        close(chip);
#else
        (void)pin;(void)low;
#endif
    }
    Signal read(){
#ifdef __linux__
        if(fd>=0){
            gpio_v2_line_values val{};
            val.mask=1;
            if(ioctl(fd,GPIO_V2_LINE_GET_VALUES_IOCTL,&val)==0)
                return val.bits&1?Signal::active:Signal::idle;
            perror("GPIO read");
            close(fd);
            fd=-1;
        }
#endif
        return Signal::missing;
    }
    ~Motion(){
#ifdef __linux__
        if(fd>=0)close(fd);
#endif
    }
};
