#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <string>
#include <string_view>
#include <vector>

namespace lake {
constexpr std::array<int,6> previewHours{6,9,12,15,18,23};
constexpr int previewCount=previewHours.size();
inline std::tm sceneTime(std::tm local,int scene){
    if(scene){
        local.tm_hour=previewHours.at(scene-1);
        local.tm_min=local.tm_sec=0;
    }
    return local;
}

using Color = uint32_t;
constexpr int W=640,H=360;
constexpr Color ink=0x89ffad,bg=0x020c09;
inline double smooth(double v){
    v=std::clamp(v,0.,1.);
    return v*v*(3-2*v);
}
inline Color mix(Color a,Color b,double f){
    if(f>=1) return b;
    if(f<=0) return a;
    Color out=0;
    for(int k:{0,8,16}){
        int x=(a>>k)&255,y=(b>>k)&255;
        out |= Color(x+(y-x)*f+.5)<<k;
    }
    return out;
}

struct Sun {
    double x,y;
    int radius;
    Color tint;
};

inline Sun sunAt(double hour){
    // Constant horizontal speed and a parabolic arc, independent of the text.
    const double t=(hour-12)/6;
    const double edge=std::min(1.,std::abs(t));
    const double x=320+240*t;
    const double y=23+161*t*t;
    const Color horizon=t<0?0xffce69:0xff944b;
    return {x,y,17+int(std::round(7*smooth((edge-.67)/.33))),
            mix(0xfffef1,horizon,smooth(edge))};
}

struct Frame {
    std::array<int,W> skyline{};
    std::vector<unsigned char> foreground=std::vector<unsigned char>(W*H);
    bool protect=false;
    std::vector<Color> pixels=std::vector<Color>(W*H,bg);
    void box(double x,double y,int w,int h,double a=1,Color col=ink){
        int left=std::lround(x),top=std::lround(y);
        for(int j=std::max(0,top);j<std::min(H,top+h);++j)
            for(int i=std::max(0,left);i<std::min(W,left+w);++i){
                if(protect)foreground[j*W+i]=1;
                auto &p=pixels[j*W+i];
                p=mix(p,col,a);
            }
    }

    void text(const std::string& str,int x,int y,int z,double a=1,bool center=false,Color col=ink,int space=1){
        static constexpr std::string_view chars="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ:>-. /~%()";
        static constexpr uint64_t glyph[]={
0x0e11131519110eULL, 0x040c040404040eULL, 0x0e11010204081fULL, 0x1e01010e01011eULL,
0x02060a121f0202ULL, 0x1f10101e01011eULL, 0x0e10101e11110eULL, 0x1f010204080808ULL,
0x0e11110e11110eULL, 0x0e11110f01010eULL, 0x0e11111f111111ULL, 0x1e11111e11111eULL,
0x0f10101010100fULL, 0x1e11111111111eULL, 0x1f10101e10101fULL, 0x1f10101e101010ULL,
0x0f10101311110fULL, 0x1111111f111111ULL, 0x0e04040404040eULL, 0x0702020212120cULL,
0x11121418141211ULL, 0x1010101010101fULL, 0x111b1515111111ULL, 0x11191513111111ULL,
0x0e11111111110eULL, 0x1e11111e101010ULL, 0x0e11111115120dULL, 0x1e11111e141211ULL,
0x0f10100e01011eULL, 0x1f040404040404ULL, 0x1111111111110eULL, 0x11111111110a04ULL,
0x1111111515150aULL, 0x11110a040a1111ULL, 0x11110a04040404ULL, 0x1f01020408101fULL,
0x00040000000400ULL, 0x00100804081000ULL, 0x0000001f000000ULL, 0x00000000000004ULL,
0x0ULL, 0x01010204081010ULL, 0x0c120c00000000ULL, 0x19190204081313ULL,
0x02040808080402ULL, 0x08040202020408ULL,
        };
        static_assert(sizeof(glyph)/sizeof(*glyph)==chars.size());
        int step=(5+space)*z;
        if(center)x-=(int(str.size())*step-space*z)/2;
        for(char ch:str){
            auto n=chars.find(ch);
            if(n!=std::string_view::npos)
                for(int r=0;r<7;r++)for(int b=0;b<5;b++)
                    if((glyph[n]>>((6-r)*8+4-b))&1)box(x+b*z,y+r*z,z,z,a,col);
            x+=step;
        }
    }

    void landscape(double hour,double cover=0){
        // Restart the same random sequence so the terrain stays fixed all day.
        int64_t seed=387;
        auto rnd=[&](){seed=seed*16807%2147483647;return seed/2147483647.;};
        double light=smooth((7.5-std::abs(hour-12))/3);
        double warm=1-smooth(std::abs(std::abs(hour-12)-6)/2);
        double night=(1-smooth((light-.02)/.44))*(1-cover);
        Color gold=mix(0xffda90,0xff976c,smooth((hour-10)/4));
        Color haze=mix(0x69edd4,gold,warm);
        const Sun sun=sunAt(hour);
        const double sunlight=smooth(light*3)*(1-cover);
        for(int y=0;y<270;y+=2){
            double f=y/270.,edge=warm*exp(-pow((y-203)/62.,2));
            box(0,y,W,2,light*(.045+.6*f*f),0x52d0dc);
            box(0,y,W,2,edge*.53,gold);
        }
        for(int j=0;j<145;j++){
            int x=rnd()*W,y=rnd()*210;
            double a=(.2+rnd()*.6)*night;
            if(x>107&&x<531&&y>22&&y<183)continue;
            box(x,y,2,2,a);
            if(j%11==0){box(x-2,y,6,2,a);box(x,y-2,2,6,a);}
        }
        auto disk=[&](double x,double y,int r,double a,Color tint){
            for(int k=5;k>=0;k--){
                int radius=r+k*8;
                for(int v=-radius;v<=radius;v+=k?2:1){
                    int w=sqrt(radius*radius-v*v);
                    if(!k&&v>r*.4&&v%4==0)continue;
                    box(x-w,y+v,w*2+1,k?2:1,k?.036*a:a,tint);
                }
            }
        };
        if(sunlight>0)disk(sun.x,sun.y,sun.radius,sunlight,sun.tint);
        const int clouds[][3]={{-15,79,100},{26,146,145},{480,158,137},{550,88,120},{248,201,108}};
        if(!cover)for(auto [x,y,w]:clouds){
            for(int v=0;v<10;v++)
                box(x+v*3+sin(v*1.7+x)*5,y-v*2,w*(1-v/11.),2,light*(.12+.12*cos(v)),haze);
            box(x-10,y+5,w+21,2,light*.36,haze);
        }
        if(cover)box(0,0,W,270,cover*.32,bg);
        skyline.fill(270);
        for(int k=0;k<3;k++){
            double y0=0;
            for(int x=0;x<W;x+=2){
                double t=x+73*k;
                y0=.79*y0+(rnd()-.5)*5;
                int y=2*floor((225+k*18-65*pow(std::abs(x-320)/320.,1.4)+14*sin(t/35)+8*sin(t/14)+y0)/2);
                y=std::min(y,269);
                skyline[x]=skyline[x+1]=std::min(skyline[x],y);
                double opacity[]={.32+.17*light,.2+.1*light,.1+.04*light};
                box(x,y,2,270-y,1,mix(bg,mix(ink,haze,light*.7),opacity[k]));
                if(!k&&x%6==0)box(x,y,2,2,.48);
                if(!k&&y<198)box(x,y,2,2+floor((198-y)*.23*(1+sin(x))),.6*light,haze);
            }
        }
        box(0,270,W,90,light*.19,haze);
        box(0,270,W,1,.6);
        for(int j=0;j<520;j++){
            int y=272+int(rnd()*88);
            double x=rnd()*W;
            int len=ceil(rnd()*18);
            box(x,y,len,1,rnd()*(.23+light*.22),mix(ink,haze,light));
            if(j%5==0){
                double dx=(rnd()-.5)*(y-238);
                int w=ceil(rnd()*14);
                double a=rnd()*.8;
                box(sun.x+dx*.72-w/2.,y,w,1,a*sunlight,sun.tint);
            }
        }
        auto pine=[&](int x,int y,int height){
            box(x-1,y-height,3,height,1,bg);
            for(int p=std::max(0,x-1);p<std::min(W,x+2);p++)skyline[p]=std::min(skyline[p],y-height);
            for(int j=3;j<height*.91;j+=2){
                int w=j*(.12+.1*rnd())+j%11*.32;
                box(x-w,y-height+j,w*2+1,3,1,bg);
                for(int p=std::max(0,x-w);p<std::min(W,x+w+1);p++)skyline[p]=std::min(skyline[p],y-height+j);
                if(j%6==1)box(x+w,y-height+j,2,2,.38);
            }
        };
        for(int x=0;x<W;x+=2){
            int edge=std::min(x,W-x);
            int y=round(264+edge*.27+5*sin(x/23.)+rnd()*4);
            if(edge<300){
                box(x,y,2,H-y,1,bg);
                if(x%6==0)pine(x,y,pow(1-edge/300.,2)*(26+rnd()*100)+6);
            }
        }
        pine(44,301,169);pine(92,300,101);pine(607,308,142);
    }
    // Two sliding box passes approximate the preview's soft phosphor bloom.
    void bloom(){
        auto soft=pixels;
        for(int pass=0;pass<2;pass++){
            for(int step:{1,W}){
                auto src=soft;
                int length=step==1?W:H;
                for(int line=0;line<W*H/length;line++){
                    int base=step==1?line*W:line;
                    int sum[3]={};
                    auto add=[&](int i,int sign){
                        Color v=src[base+std::clamp(i,0,length-1)*step];
                        for(int k=0;k<3;k++)sum[k]+=sign*int((v>>(8*k))&255);
                    };
                    for(int i=-4;i<=4;i++)add(i,1);
                    for(int i=0;i<length;i++){
                        soft[base+i*step]=sum[0]/9+((sum[1]/9)<<8)+((sum[2]/9)<<16);
                        add(i-4,-1);add(i+5,1);
                    }
                }
            }
        }
        for(int i=0;i<W*H;i++){
            Color out=0;
            for(int k:{0,8,16}){
                int v=((pixels[i]>>k)&255)+(((soft[i]>>k)&255)*3/8);
                out|=Color(std::min(v,255))<<k;
            }
            pixels[i]=out;
        }
    }
    void draw(std::tm local,bool scan=true,bool glow=true,bool military=false,double solarHour=-1,double cover=0){
        std::fill(pixels.begin(),pixels.end(),bg);
        const double hour=solarHour<0?local.tm_hour+local.tm_min/60.:solarHour;
        landscape(hour,cover);
        std::fill(foreground.begin(),foreground.end(),0);
        protect=true;
        char date[48],clock[8];
        strftime(date,sizeof date,"%A  %d %b",&local);
        strftime(clock,sizeof clock,military?"%H:%M":"%I:%M",&local);
        for(char& ch:date){if(!ch)break;if(ch>='a'&&ch<='z')ch-=32;}
        text(date,321,171,2,.92,true,bg,2);
        // Outline only the strokes, leaving the sun visible between them.
        const auto sun=sunAt(hour);
        if(sun.y+sun.radius>=48 && sun.y-sun.radius<=145){
            for(int dx:{-2,2})for(int dy:{-2,2}){
                text(clock,310+dx,51+dy,13,1,true,bg);
            }
            for(int dx:{-1,1})for(int dy:{-1,1})
                if(!military)text(local.tm_hour<12?"AM":"PM",508+dx,128+dy,2,1,false,bg);
        }
        text(clock,310,51,13,1,true);
        if(!military)text(local.tm_hour<12?"AM":"PM",508,128,2,.85);
        text(date,320,169,2,.98,true,ink,2);
        text(">",28,328,2);
        protect=false;
        for(int y=327;y<344;y++)std::fill_n(foreground.begin()+y*W+43,12,1);
        if(glow)bloom();
        if(scan)for(int y=1;y<H;y+=2)box(0,y,W,1,.14,bg);
    }
};
}
