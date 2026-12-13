#pragma once
#include "lake.hpp"

namespace rescue {
constexpr int width=4*lake::W, home=2450, roof=216, water=310, capacity=6;
constexpr int shelter=home+94;
constexpr double cruise=165,fast=275;
// One independent arc per swimmer. Use simulation time so pause freezes
// tumbling, splash and recovery, even if another swimmer is already hooked.
struct Toss {
    static constexpr double gravity=500, submerged=1.;
    double start=0,impact=-10,x=0,y=0,vx=0,vy=0;
    double horizontal(double age)const{
        double pos=x+vx*age;
        // Bounce back into open water at the west edge or the base seawall.
        if(pos<50)return 50+(50-pos)*.65;
        if(pos>home-120)return home-120-(pos-(home-120))*.65;
        return pos;
    }
    double vertical(double age)const{return y+vy*age+gravity*age*age/2;}
    int launch(double now,double bx,double by,double speed){
        start=now;
        x=bx;
        y=by-3;
        vx=std::clamp(speed*.68,-245.,245.);
        vy=-std::min(155.,100+std::abs(vx)*.24);
        double duration=(sqrt(vy*vy+2*gravity*(water-y))-vy)/gravity;
        impact=start+duration;
        return int(round(horizontal(duration)));
    }
    bool available(double now)const{return now>=impact+submerged;}
};

struct Game {
    // World coordinates track the winch, two pixels above the belly.
    double x=home,y=roof-2,vx=0,vy=0,time=0,idle=0;
    double length=0,angle=0,omega=0;
    bool left=true,landed=true,paused=false;
    bool w=false,a=false,s=false,d=false,lower=false;
    bool boost=false;
    double exitDelay=0,grabbedAt=-1,boardedAt=-1;
    std::array<double,capacity> runners{}; // World x, zero for an unused slot.
    int aboard=0,saved=0,hook=-1;
    // The first six are swimmers, including the pair beside the wreck.
    // Deck positions are relative to the center of each vessel.
    static constexpr int wreck=1970,raft=6,trawler=8,ferry=10;
    static constexpr std::array<int,18> initial={
        2220,wreck+44,wreck-44,1510,405,115,
        -11,11, -12,11, -77,-55,-33,-11,11,33,55,77
    };
    std::array<int,initial.size()> sites=initial;
    std::array<bool,initial.size()> rescued{};
    std::array<Toss,initial.size()> tosses{};
    double roundStart=0,ferrySeen=-1;
    static constexpr double sinkSeconds=60;
    // The deck goes awash first, then the wheelhouses and mast lights.
    double sink()const{
        if(ferrySeen<0)return 0;
        double progress=(time-ferrySeen)/sinkSeconds;
        return progress<.75?48*progress:std::min(60.,36+96*(progress-.75));
    }
    bool awash()const{return sink()>=36;}
    struct Deck {double x,y,vx; int halfWidth;};
    Deck deck(int vessel)const{
        double t=time-roundStart;
        if(vessel==raft)return {1730+55*sin(.24*t),water-6+1.5*sin(3*t),13.2*cos(.24*t),25};
        if(vessel==trawler)return {1110+145*sin(.32*t),water-16+sin(2*t),46.4*cos(.32*t),43};
        return {690,water-36+sink(),0,99};
    }
    int vessel(int i)const{
        // A thrown passenger returns as a swimmer, independent of their boat.
        if(i<raft||tosses[i].impact>=0||(i>=ferry&&awash()))return -1;
        return i<ferry?(i<trawler?raft:trawler):ferry;
    }
    int waiting(int first,int end)const{
        int count=0;
        for(int i=first;i<end;++i)
            if(!rescued[i]&&hook!=i&&tosses[i].impact<0)++count;
        return count;
    }
    double targetX(int i)const{
        // Ferry offsets stay relative to the wreck after people start floating.
        if(i>=ferry&&tosses[i].impact<0)return deck(ferry).x+sites[i];
        int v=vessel(i);
        return sites[i]+(v<0?0:deck(v).x);
    }
    double surface(int i)const{
        int v=vessel(i);
        return v<0?water:deck(v).y;
    }
    double basketFloor()const{
        // A fallen rider in front of a hull still has to be reachable.
        double bx=basketX();
        if(hook>=0){
            int v=vessel(hook);
            if(v<0)return water;
            auto boat=deck(v);
            return std::abs(bx-boat.x)<=boat.halfWidth?boat.y-3:water;
        }
        for(int i=0;i<int(sites.size());++i)
            if(!rescued[i]&&vessel(i)<0&&std::abs(bx-targetX(i))<=10)return water;
        for(int v:{raft,trawler,ferry}){
            auto boat=deck(v);
            if(std::abs(boat.x-bx)<=boat.halfWidth)return std::min(double(water),boat.y-3);
        }
        return water;
    }
    void pickup(double speed){
        for(int i=0;i<int(sites.size());++i){
            if(rescued[i]||!tosses[i].available(time))continue;
            int v=vessel(i);
            double reach=v==raft?6:v==trawler?8:10;
            if(std::abs(targetX(i)-basketX())>reach||
               std::abs(basketY()-(surface(i)-5))>8)continue;
            if(v==trawler&&std::abs(speed-deck(v).vx)>30)continue;
            grabbedAt=time;
            hook=i;
            return;
        }
    }
    double strain=0,thrownAt=-10;
    // Signed seconds of steady travel with this rider. West is negative.
    double runUp=0;
    bool braced()const{return std::abs(runUp)>=1.-1e-9;}
    void throwRider(double speed){
        sites[hook]=tosses[hook].launch(time,basketX(),basketY(),speed);
        thrownAt=time;
        hook=-1;
        strain=runUp=0;
    }
    double basketX()const{return x+length*sin(angle);}
    double basketY()const{return y+length*cos(angle);}
    int camera()const{return std::clamp(int(std::round(x))-320,0,width-lake::W);}
    bool unloading()const{
        return landed&&(aboard||std::any_of(runners.begin(),runners.end(),[](double pos){return pos>0;}));
    }
    void unload(double dt){
        exitDelay-=dt;
        if(aboard&&exitDelay<=0){
            runners[--aboard]=x;
            exitDelay=.34;
        }
        for(double& pos:runners){
            if(!pos)continue;
            pos+=68*dt;
            if(pos>=shelter){pos=0;++saved;}
        }
        if(!unloading()&&std::all_of(rescued.begin(),rescued.end(),[](bool b){return b;})){
            rescued.fill(false);
            sites=initial;
            tosses={};
            ferrySeen=-1;
            roundStart=time;
        }
    }
    double pitch()const{
        if(landed)return 0;
        double speed=std::abs(vx);
        double lean=.04*vx/cruise+std::copysign(.14*std::max(0.,speed-cruise)/(fast-cruise),vx);
        return std::clamp(lean+.065*(int(d)-int(a)-vx/(boost?fast:cruise)),-.21,.21);
    }
    void pause(){paused=true;w=a=s=d=lower=boost=false;}
    void key(int k,bool down){
        if(paused)return;
        switch(k){
            case 'W':w=down;break;
            case 'A':a=down;break;
            case 'S':s=down;break;
            case 'D':d=down;break;
            case ' ':lower=down;break;
        }
    }
    void step(double dt){
        time+=dt;
        if(w||a||s||d||lower)idle=0;
        else if((idle+=dt)>=60){pause();return;}
        if(unloading()){unload(dt);return;}
        if(landed&&!w)return;
        landed=false;
        double oldV=vx,oldBasket=basketX();
        vx+=((boost?fast:cruise)*(int(d)-int(a))-vx)*(1-exp(-6*dt));
        vy+=(110*(int(s)-int(w))-vy)*(1-exp(-8*dt));
        if(std::abs(vx)>10)left=vx<0;
        double nx=x+vx*dt,ny=y+vy*dt;
        x=std::clamp(nx,46.,width-46.);
        if(nx!=x)vx=0;
        // A low approach meets the wall. Fly above it to reach the pad.
        if(x>home-112&&y>roof-2){x=home-112;vx=0;}
        if(ferrySeen<0){
            auto ship=deck(ferry);
            if(ship.x+ship.halfWidth>camera()&&ship.x-ship.halfWidth<camera()+lake::W)
                ferrySeen=time;
        }
        double floor=x>home-112?roof-2:water-10;
        y=std::clamp(ny,62.,floor);
        if(ny!=y)vy=0;

        // Damped pendulum driven by horizontal acceleration of the winch.
        // Short lines settle quickly instead of whipping through the cabin.
        length=std::clamp(length+(lower&&aboard<capacity?68:-85)*dt,0.,std::min(90.,water-y));
        if(length>0){
            double gravity=590*sin(angle),accel=(vx-oldV)/dt;
            omega-=dt*((gravity+accel*cos(angle))/std::max(16.,length)+2.5*omega);
            angle+=omega*dt;
            if(std::abs(angle)>1.12){angle=std::copysign(1.12,angle);omega=0;}
            length=std::min(length,std::max(1.,(basketFloor()-y)/cos(angle)));
            if(hook>=0){
                int direction=int(d)-int(a);
                double speed=(basketX()-oldBasket)/dt;
                // Opposite thrust while still moving throws the rider forward.
                // Ignore residual drift once the helicopter has nearly stopped.
                if(direction*oldV < -20){
                    throwRider(oldV>0?std::max(speed,oldV):std::min(speed,oldV));
                }else{
                    if(vx==0||runUp*vx<0||(!direction&&std::abs(vx)<cruise/2))runUp=0;
                    if(direction&&!boost&&vx*direction>0){
                        runUp=direction*std::min(1.,std::abs(runUp)+dt);
                    }
                    // Sustain a prepared boost indefinitely, but keep the grace
                    // period for a short Shift tap from a hover.
                    if(!braced()&&boost&&std::abs(vx)>cruise&&std::abs(speed)>205){
                        strain+=dt;
                        if(strain>=.18)throwRider(speed);
                    }else strain=0;
                }
            }
            if(hook<0)pickup((basketX()-oldBasket)/dt);
        }else{
            angle=omega=strain=runUp=0;
            if(hook>=0){
                rescued[hook]=true;
                boardedAt=time;
                ++aboard;
                hook=-1;
            }
        }
        if(std::abs(x-home)<=40&&y==roof-2&&s&&std::abs(vx)<35&&!length){
            landed=true;
            vx=vy=0;
            exitDelay=.2;
        }
    }
    void advance(double seconds){
        // Subdivide long display frames so the basket cannot skip a swimmer.
        double elapsed=std::min(.1,seconds);
        int steps=int(ceil(elapsed*120));
        for(int i=0;!paused&&i<steps;++i)step(elapsed/steps);
    }
};

constexpr lake::Color white=0xc1ffdc, mint=0x77ffb3, teal=0x309972,
                      dark=0x105245, black=0x010907, amber=0xffad40;

// Cache two scenery panels. The horizon moves one pixel per three flown.
inline std::vector<lake::Color> panorama(){
    lake::Frame east,west;
    east.moving=true;
    east.landscape(18+37./60,0,lake::Seattle,.12);
    lake::Frame::wheel([&](int x,int y,int w,int h,double a,lake::Color c){
        east.box(x,y,w,h,a,c);
    },0,0x669d90,0xffd38d);
    for(int y=0;y<lake::H;++y){
        auto row=east.pixels.begin()+y*lake::W;
        if(y<268)west.box(0,y,640,1,1,y<180?row[0]:
            lake::mix(east.pixels[180*640],0x413c34,(y-180)/88.));
        else std::reverse_copy(row,row+640,west.pixels.begin()+640*y);
    }
    for(int i=1;i<96;++i)west.box(i*277%640,i*71%160,1,1,.5,mint);
    for(int x=0;x<640;x+=2){
        int h=58+17*sin(x*.024)+8*sin(x*.083)+3*sin(x*.47);
        west.box(x,268-h,2,h,1,0x365451);
        int hill=24+16*cos(x*.031)+3*cos(x*.56);
        west.box(x,268-hill,2,hill,1,0x102d29);
        if(x%6==0){
            int size=4+(x*53)%9;
            for(int j=0;j<size;++j)
                west.box(x-j/4,268-hill-size+j,1+2*(j/4),2,1,0x102d29);
        }
    }
    // Lighthouse on the western headland.
    for(int j=0;j<37;++j){
        west.box(159-j/12,194+j,8+j/6,1,0x91baab);
        west.box(163,194+j,4+j/12,1,0x31564d);
    }
    west.box(156,191,14,3,1,black);
    west.box(159,185,8,6,1,0xffda90);
    west.box(157,183,12,2,1,black);
    west.box(161,180,4,3,1,black);
    std::vector<lake::Color> result;
    result.reserve(1280*360);
    for(int y=0;y<360;y++)for(auto panel:{&west,&east}){
        auto row=panel->pixels.begin()+640*y;
        result.insert(result.end(),row,row+640);
    }
    return result;
}

// The same bright head and life vest identify a survivor from water to shelter.
// Positions are relative to the top of the head, in logical pixels.
struct Survivor {
    lake::Frame& f;
    int x,y;
    void limb(int ax,int ay,int bx,int by,lake::Color color)const{
        int n=std::max({1,std::abs(bx-ax),std::abs(by-ay)});
        for(int i=0;i<=n;++i)
            f.box(x+ax+(bx-ax)*i/n,y+ay+(by-ay)*i/n,1,1,1,color);
    }
    void body()const{
        f.box(x-2,y-1,5,8,.95,black);
        f.box(x-1,y,3,2,1,white);
        f.box(x,y+2,1,1,1,mint);
        f.box(x-2,y+3,5,3,1,amber);
        f.box(x,y+3,1,3,1,black);
        f.box(x-1,y+6,3,1,1,mint);
    }
    void arm(int side,int elbowX,int elbowY,int handX,int handY)const{
        limb(side*2,3,elbowX,elbowY,mint);
        limb(elbowX,elbowY,handX,handY,white);
        f.box(x+handX,y+handY,2,1,1,white);
    }
};

inline void tumble(lake::Frame& f,const Toss& arc,double now,int cam){
    double age=now-arc.start;
    int x=int(round(arc.horizontal(age)))-cam,y=int(round(arc.vertical(age)));
    if(x<-10||x>lake::W+10)return;
    double angle=std::copysign(age*10,arc.vx),c=cos(angle),s=sin(angle);
    auto dot=[&](int u,int v,lake::Color color){
        f.box(x+round(u*c-v*s),y+round(u*s+v*c),2,2,1,color);
    };
    int kick=int(round(2*sin(age*27)));
    for(int side:{-1,1}){
        for(int j=1;j<=5;++j){
            dot(side*j,-1+(side*kick-2)*j/5,j==5?white:mint);
            dot(side*(1+j*(2+side*kick)/5),j+1,j==5?mint:teal);
        }
    }
    for(int u=-2;u<=1;++u)for(int v=-2;v<=1;++v)dot(u,v,black);
    for(int u=-1;u<=1;++u)dot(u,0,amber);
    dot(0,-2,mint);
    dot(-1,-4,white);
    dot(0,-4,white);
}

inline void splash(lake::Frame& f,int x,double age){
    for(int side:{-1,1}){
        // Stagger the spray so the crown breaks into individual droplets.
        for(int i=0;i<9;++i){
            double u=(age-.008*i)/(.4+.021*i);
            if(u<0||u>1)continue;
            double h=4*u*(1-u)*(9+(i*7)%18);
            double dx=side*(1+u*(5+i*4));
            f.box(x+dx,water-h,2,2,1-u*.45,white);
            f.box(x+dx,water-h+2,2,int(h*(1-u)*.8),1-u,mint);
        }
        for(int i=0;i<3;++i){
            double u=age-i*.13;
            if(u>=0&&u<1)f.box(x+side*(5+31*u)-6,water+i*2,12,1,1-u,mint);
        }
    }
    if(age<.35)f.box(x-9,water-1,19,3,1-age/.35,white);
}

inline void swimmers(lake::Frame& f,const Game& g,int cam){
    for(int i=0;i<int(g.rescued.size());++i){
        if(g.rescued[i])continue;
        const auto& arc=g.tosses[i];
        double sinceSplash=g.time-arc.impact;
        if(sinceSplash<0){tumble(f,arc,g.time,cam);continue;}
        int sx=int(round(g.targetX(i)))-cam;
        if(sx<-40||sx>=lake::W+40)continue;
        if(sinceSplash<1.3)splash(f,sx,sinceSplash);
        if(!arc.available(g.time))continue;
        bool caught=g.hook==i;
        double age=g.time-g.grabbedAt;
        if(caught&&age>=.55)continue;
        double t=g.time+i*.73;
        bool onDeck=g.vessel(i)>=0;
        if(onDeck&&caught)continue;
        int surface=onDeck?int(round(g.surface(i))):water+int(round(1.3*sin(t*4)));
        if(!caught){
            double dx=g.basketX()-g.targetX(i);
            bool reach=g.hook<0&&g.length>0&&std::abs(dx)<21&&g.basketY()>surface-36;
            int side=reach?(dx<0?-1:1):(i%2?1:-1);
            int bob=int(round(sin(t*6)));
            double back=sinceSplash-Toss::submerged;
            if(back<.4)bob-=int(round(5*sin(back*7.854)));
            Survivor p{f,sx,onDeck?surface-11:surface-8+bob};
            if(onDeck)for(int leg:{-1,1})p.limb(leg,7,leg*2,10,mint);
            p.body();
            if(reach){
                // Both hands go up before contact, tilted toward the cable.
                p.arm(side,side*4,1,side*5,-2);
                p.arm(-side,-side*3,1,-side*2,-2);
            }else if(back<1.35){
                int fist=int(round(2*sin(back*21)));
                p.arm(side,side*4,3,side*4,-1+fist);
                f.box(sx+side*4-1,p.y-2+fist,3,3,1,white);
                p.arm(-side,-side*3,5,-side*2,6);
            }else{
                int wave=int(round(2*sin(t*10)));
                p.arm(side,side*4,1,side*(4+wave),-2+std::abs(wave)/2);
                p.arm(-side,-side*4,5,-side*5,6-bob);
            }
        }
        if(onDeck)continue;
        for(int side:{-1,1}){
            for(int j=0;j<3;++j){
                double ripple=fmod(t*1.7+j,3.);
                f.box(sx+side*(5+ripple*5)-2,surface+1+j%2,5,1,.8-ripple*.25,mint);
            }
            if(caught){
                double u=age/.55;
                f.box(sx+side*(3+u*16),surface-24*u*(1-u),2,2,1-u,white);
                f.box(sx+side*(4+u*22),surface-14*u*(1-u),2,1,1-u,mint);
            }
        }
        f.box(sx-4,surface,9,1,caught?1-age/.55:1,white);
    }
}

inline void passenger(lake::Frame& f,const Game& g,int bx,int by,int cam){
    // Pull across the last few pixels from the pickup site, then hold the rail.
    double age=g.time-g.grabbedAt;
    double pull=1-lake::smooth(age/.24);
    int offset=int(round(std::clamp(g.targetX(g.hook)-cam-bx,-9.,9.)*pull));
    int drop=int(round(std::clamp(g.surface(g.hook)-by,0.,7.)*pull));
    Survivor p{f,bx+offset,by-7+drop};
    p.body();
    for(int side:{-1,1}){
        int grip=side*3-offset;
        p.arm(side,(side*3+grip)/2,3-drop/2,grip,6-drop);
        int kick=int(round(1.5*sin(age*12)));
        p.limb(side,7,side*2+kick,10,side>0?mint:teal);
    }
}

inline void runner(lake::Frame& f,int x,double distance){
    // Each foot alternates between ground contact and a tucked recovery.
    double step=distance*6.283185307/22;
    int bounce=int(round(std::abs(sin(step))));
    Survivor p{f,x,roof-11-bounce};
    for(int side:{-1,1}){
        double stride=side*sin(step),lift=std::max(0.,side*cos(step));
        int foot=int(round(4*stride)),height=10+bounce-int(round(3*lift));
        int knee=int(round(2*stride+2*lift));
        auto color=side>0?mint:teal;
        p.limb(0,6,knee,8,color);
        p.limb(knee,8,foot,height,color);
        f.box(x+foot,p.y+height,2,1,1,color);
        int swing=int(round(-3*stride));
        p.limb(0,3,swing,5,color);
        p.limb(swing,5,swing+2,4-swing/2,white);
    }
    p.body();
}

// Emit smoke from the engine amidships. Older puffs stay behind as the
// fishing boat changes course, while the flames stay on the deck.
inline void engineFire(lake::Frame& f,int x,int y,double t){
    for(int i=0;i<14;++i){
        double age=fmod(t+i*.14,1.96);
        int px=x+int(145*(sin(.32*(t-age))-sin(.32*t))+4*sin(6*age+i));
        int py=y-12-int(31*age);
        int radius=3+int(5*age);
        for(int j=-radius;j<=radius;j+=2){
            int w=int(sqrt(radius*radius-j*j));
            f.box(px-w,py+j,2*w+1,2,.82*(1-age/2),j<-radius/2?0x52615b:0x101b19);
        }
    }
    int tick=int(t*13);
    for(int i=-7;i<=7;++i){
        int height=4+(7-std::abs(i))*2+int(4*sin(tick*1.3+i*.9)+3*sin(tick*.7-i*.5));
        for(int j=0;j<height;++j){
            int sway=int(j*.17*sin(tick*.9+j*.35));
            auto color=j<height*.32?0xfff2aa:j<height*.7?amber:0xff5327;
            f.box(x+i+sway,y-j-1,2,1,1,color);
        }
    }
    for(int i=0;i<6;++i){
        double age=fmod(t*1.8+i*.17,1.);
        f.box(x+7*sin(i*3+age*5),y-9-29*age,1,2,1-age,amber);
        f.box(x-7+5*sin(tick+i),water+2+2*i,13-i,1,.72-i*.1,amber);
    }
}

// All vessel art uses the same deck coordinates as the winch and passengers.
inline void vessels(lake::Frame& f,const Game& g,int cam){
    int wreck=Game::wreck-cam;
    // Inverted keel and a broken mast trailing into the water.
    for(int j=0;j<11;++j){
        int r=12+int(17*sqrt(j/10.));
        f.box(wreck-r,water-10+j,2*r,1,1,j<2?white:j==7?amber:dark);
    }
    f.box(wreck-10,water-17,9,7,1,teal);
    for(int j=0;j<25;j++)f.box(wreck+8+j,water+1+j/4,2,1,1,mint);
    f.box(wreck-34,water+1,64,1,1,mint);
    f.box(wreck-19,water+4,22,1,.65,teal);

    for(int v:{Game::raft,Game::trawler,Game::ferry}){
        auto deck=g.deck(v);
        int x=int(round(deck.x))-cam,y=int(round(deck.y)),r=deck.halfWidth;
        if(x+r<-40||x-r>680)continue;
        // Clip the hull and fittings to the waterline as the ferry sinks.
        auto paint=[&](int dx,int dy,int w,int h,lake::Color color){
            int top=y+dy;
            if(top<=water)f.box(x+dx,top,w,std::min(h,water+1-top),1,color);
        };
        if(v==Game::raft){
            paint(-r+3,-2,2*r-6,8,black);
            paint(-r,0,2*r,4,amber);
            paint(-r+2,4,2*r-4,2,dark);
            for(int dx:{-21,-6,4,19})paint(dx,0,2,4,black);
            paint(-19,0,38,1,white);
            paint(-1,-5,2,5,amber);
        }else if(v==Game::trawler){
            int dir=deck.vx>=0?1:-1;
            auto boat=[&](int dx,int dy,int w,int h,lake::Color c){
                paint(dir>0?dx:-dx-w,dy,w,h,c);
            };
            for(int j=0;j<17;j++)
                boat(-r+j/3,j,2*r-j,1,j<2?white:j<9?dark:j<11?amber:black);
            boat(17,-15,19,15,teal);
            boat(15,-17,23,2,white);
            for(int k=0;k<3;k++)boat(19+k*5,-13,4,6,black);
            boat(22,-29,2,12,mint);
            boat(19,-30,8,1,white);
            boat(21,-33,3,2,fmod(g.time,1)<.4?amber:dark);
            boat(-30,-23,2,23,teal);
            for(int j=0;j<17;++j)boat(-30-j,-23+j/2,2,1,mint);
            boat(-46,-15,1,10,mint);
            boat(-47,-5,3,3,amber);
            engineFire(f,x,y,g.time-g.roundStart);
            for(int j=0;j<8;j++)
                f.box(x-dir*(39+j*4+int(fmod(g.time*36,4))),water+1+j%3,5,1,.85-j*.09,mint);
        }else{
            if(g.sink()>=60)continue;
            for(int j=0;j<38;++j){
                int cut=std::max(0,j-21);
                paint(-r+cut,j,2*(r-cut),1,j<2?white:j<17?0x508f80:j<22?mint:black);
            }
            for(int j=-91;j<=89;j+=9){
                paint(j,5,7,9,black);
                paint(j+1,6,5,6,(j+int(g.time*2))%5==0?dark:0xffd38d);
                paint(j+1,24,4,4,teal);
            }
            for(int sign:{-1,1}){
                paint(sign*92-5,-12,12,12,teal);
                paint(sign*92-7,-14,14,2,white);
                paint(sign*92-3,-10,8,5,black);
                paint(sign*92,-22,2,8,teal);
                paint(sign*92-1,-24,4,3,fmod(g.time,1)<.5?amber:white);
            }
            for(int j=-85;j<86;j+=17)
                f.box(x+j,water+2+int(sin(g.time*4+j)*2),13,1,.8,mint);
        }
        f.box(x-r+4,water+1,2*r-8,1,.66,teal);
    }
}

inline const char* localHint(const Game& g){
    if(std::abs(g.x-Game::wreck)<105&&g.waiting(1,3))
        return "CAPSIZED SAILBOAT   CHECK BOTH SIDES";
    if(std::abs(g.x-g.deck(Game::raft).x)<105&&g.waiting(Game::raft,Game::trawler))
        return "DRIFTING RAFT   CENTER THE BASKET ON ONE PERSON";
    if(std::abs(g.x-g.deck(Game::trawler).x)<155&&g.waiting(Game::trawler,Game::ferry))
        return "BOAT ON FIRE   MATCH SPEED OR WAIT FOR THE TURN";
    if(std::abs(g.x-g.deck(Game::ferry).x)<180&&g.waiting(Game::ferry,int(g.sites.size())))
        return g.awash()?"FERRY PASSENGERS IN THE WATER":"SINKING FERRY   RETURN FOR EVERY PASSENGER";
    return g.aboard?"BASE TO THE EAST   D":"HOLD SPACE TO LOWER   RELEASE TO LIFT";
}

inline void draw(lake::Frame& f,const Game& g){
    static const auto coast=panorama();
    int cam=g.camera();
    for(int y=0;y<360;++y)
        std::copy_n(coast.begin()+1280*y+cam/3,640,f.pixels.begin()+640*y);
    vessels(f,g,cam);
    // Foreground buoys give a reading of speed even over open water.
    for(int i=170;i<width;i+=390){
        int y=332+int(2*sin(g.time*3+i));
        f.box(i-cam-5,y,11,3,1,teal);
        f.box(i-cam-1,y-7,3,7,1,black);
        f.box(i-cam-1,y-8,3,2,1,amber);
    }
    int pad=home-cam;
    f.box(pad-85,roof,200,144,1,0x051614);
    f.box(pad-85,roof,200,4,1,teal);
    f.box(pad-56,roof,112,2,1,white);
    for(int dx:{-57,55})f.box(pad+dx,roof-4,3,4,1,amber);
    f.text("H",pad,roof+12,3,1,true);
    for(int j=0;j<4;++j)for(int i=0;i<13;++i)
        f.box(pad-77+i*15,roof+48+j*22,9,12,1,(i+j*3)%5?dark:0xf2c47d);

    int door=shelter-cam;
    f.box(door-13,roof-29,28,29,1,black);
    f.box(door-14,roof-30,30,2,1,teal);
    f.box(door-7,roof-16,15,16,1,mint);
    f.box(door-5,roof-14,11,14,1,g.unloading()?dark:black);
    f.box(door-1,roof-26,3,8,1,white);
    f.box(door-4,roof-24,9,3,1,white);

    double pitch=g.pitch();
    int cx=int(std::round(g.x))-cam,cy=int(std::round(g.y));
    auto aircraft=[&](int x,int y,int w,int h,lake::Color color){
        auto edge=[](int n){return (5*n+2)/4;};
        int dx=g.left?edge(x)-25:25-edge(x+w);
        for(int i=dx;i<dx+edge(x+w)-edge(x);++i)
            f.box(cx+i,cy-25+edge(y)+round(i*pitch),1,edge(y+h)-edge(y),1,color);
    };
    auto sprite=[&](int x,int y,std::initializer_list<std::string_view> rows,bool dolphin=false){
        constexpr lake::Color palette[]={black,dark,teal,mint,white,amber};
        for(auto row:rows){
            int u=x;
            for(char c:row){
                if(c!=' '){
                    if(dolphin)aircraft(u,y,1,1,palette[c-'0']);
                    else f.box(u,y,1,1,1,palette[c-'0']);
                }
                ++u;
            }
            ++y;
        }
    };
    swimmers(f,g,cam);
    if(g.length>0){
        int bx=int(std::round(g.basketX()))-cam,by=int(std::round(g.basketY()));
        int n=int(ceil(g.length));
        for(int border:{1,0})for(int i=0;i<=n;++i)
            f.box(cx+(bx-cx)*i/n-border,cy+(by-cy)*i/n-border,
                  1+2*border,1+2*border,1,border?black:white);
    }
    int radius=5+int(17*std::abs(cos(g.time*27)));
    aircraft(22-radius,3,2*radius+1,1,white);
    aircraft(20,2,5,3,teal);
    aircraft(22,4,1,4,mint);
    if(fmod(g.time,1.)<.35)aircraft(21,0,2,2,amber);
    sprite(44,2,{
        "       44444",
        "      33332",
        "     33332",
        "     22221",
        "    22221",
        "   344443",
        "  43002003",
        " 3202020203",
        " 3200222003",
        " 3244244223",
        " 3200222003",
        "  30202023",
        "   300203",
        "    3333"},true);
    sprite(0,6,{
        "                  34444444",
        "                33221111223",
        "             3444443333333333",
        "          344444444444444444444444444444444443",
        "         3400000300002000033344443333333333332",
        "       344000020300202002033444433222222222222",
        "      3430000200300002000334444222111111111111",
        "    34330000200032222222234444221100000000000",
        "   3433000020000322222223444422110",
        "  3444444444444432222223444422110",
        "  322222222222222222223444422110",
        "   3111111111111111113444422110",
        "     222222222222222344442110",
        "        1111111111111111110",
        "           00000003444300",
        "                   232"},true);
    // Spin the enclosed tail fan.
    for(int i=-3;i<=3;++i)aircraft(49+int(round(i*cos(g.time*24))),
                                  12+int(round(i*sin(g.time*24))),1,1,white);
    double boarding=g.time-g.boardedAt;
    if(g.unloading()||(g.hook>=0&&g.length<18)||boarding<.42){
        f.box(cx-4,cy-14,9,15,1,black);
        f.box(cx-4,cy-14,9,1,1,mint);
        if(boarding<.42){
            int rise=int(round(6*lake::smooth(boarding/.32)));
            Survivor{f,cx,cy-7-rise}.body();
            int shutter=int(round(14*lake::smooth((boarding-.22)/.2)));
            f.box(cx-4,cy-14,9,shutter,1,teal);
        }
    }
    // Draw the rider over the open cabin for the last few pixels of travel.
    if(g.length>0){
        int bx=int(std::round(g.basketX()))-cam,by=int(std::round(g.basketY()));
        f.box(bx-4,by-3,8,6,1,black);
        if(g.hook>=0){
            passenger(f,g,bx,by,cam);
            sprite(bx-4,by-1,{"44444444","3      3"," 3    3","  4444"});
        }else sprite(bx-4,by-3,{"   44","  3  3","44444444","3      3"," 3    3","  4444"});
    }
    for(double pos:g.runners)if(pos)runner(f,int(round(pos))-cam,pos-g.x);
    f.box(0,0,640,37,.82,black);
    f.text("SAVED "+std::to_string(g.saved),14,12,2);
    f.text("SOUND RESCUE",320,12,2,1,true);
    f.text("ABOARD "+std::to_string(g.aboard)+"/6",502,12,2);
    const char* hint=g.unloading()?"UNLOADING   WAIT FOR ALL PASSENGERS TO REACH SAFETY":
        g.landed?"W LIFT OFF   WASD FLY   SHIFT BOOST   HOLD SPACE TO LOWER   ESC PAUSE":
        g.strain>0?"LOSING GRIP   RELEASE SHIFT":
        g.hook>=0&&g.braced()?"STEADY   BOOST SAFE IN THIS DIRECTION":
        g.hook>=0?"RELEASE SPACE TO LIFT   FLY STEADY BEFORE BOOST":
        g.time-g.thrownAt<1.8?"OVERBOARD   WATCH FOR THE SPLASH":
        g.lower&&g.length>=90&&g.y<g.basketFloor()-103?"TOO HIGH   DESCEND WITH S":
        g.aboard==capacity?"FULL   RETURN EAST TO BASE":
        g.aboard&&g.x>home-240?"RETRACT BASKET   DESCEND ON H WITH S":
        localHint(g);
    f.box(0,339,640,21,.88,black);
    f.text(hint,320,346,1,1,true);
    if(g.paused){
        f.box(124,126,392,90,.97,black);
        f.text("PAUSED",320,144,3,1,true);
        f.text("ENTER RESUME   ESC CLOCK",320,182,2,1,true);
    }
}
} // namespace rescue
