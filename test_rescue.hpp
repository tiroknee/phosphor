#pragma once
#include "lakeside.hpp"
#include <cassert>

inline void testRescue(){
    using namespace lakeside;
    UI ui;
    ui.press(' ',0);
    for(char c:std::string("RESCUE"))ui.press(c,0);
    ui.press(Enter,0);
    assert(ui.page==Rescue&&!ui.expire(500000));
    auto& g=ui.game;
    auto fly=[&](int k,int frames){
        if(k)ui.press(k,0);
        for(int i=0;i<frames;++i)g.advance(1./60);
        g.key(k,false);
    };
    auto shot=[&](std::string name){
        Screen frame;
        frame.render({},ui);
        std::ofstream out("build/rescue-"+name+".ppm",std::ios::binary);
        out<<"P6\n640 360\n255\n";
        for(auto p:frame.pixels)for(int shift:{16,8,0})out.put(char(p>>shift));
        assert(out.good());
    };
    shot("base");
    fly(Up,12);
    assert(g.landed);
    fly('W',24);
    fly('A',84);
    fly(0,60);
    assert(!g.landed&&g.left&&std::abs(g.x-g.sites[0])<3);
    fly('S',28);
    fly(0,60);
    fly(' ',78);
    assert(g.hook==0&&g.aboard==0);
    assert(g.grabbedAt>0&&g.grabbedAt<=g.time);
    shot("lift");
    fly(0,30);
    assert(g.hook==0&&g.length>0&&g.aboard==0);
    shot("ride");
    double liftTime=g.time;
    ui.press(Escape,0);
    fly(0,30);
    assert(g.time==liftTime&&g.hook==0);
    ui.press(Enter,0);
    fly(0,42);
    assert(g.boardedAt>liftTime&&g.boardedAt<=g.time);
    shot("boarding");
    assert(g.aboard==1&&g.hook<0&&g.rescued[0]);
    fly('W',30);
    fly('D',84);
    fly(0,60);
    assert(!g.left&&std::abs(g.x-rescue::home)<3);
    fly('S',60);
    assert(g.unloading()&&g.saved==0);
    fly('W',24);
    assert(g.landed&&g.aboard==0&&g.saved==0);
    fly(0,90);
    assert(g.landed&&!g.unloading()&&g.saved==1);
    fly('W',25);
    g.key(' ',true);
    fly(0,90);
    fly('A',12);
    assert(g.angle>0&&g.basketX()>g.x);
    ui.press(Escape,0);
    double x=g.x;
    fly('D',90);
    assert(g.paused&&!g.lower&&g.x==x);
    ui.press(Enter,0);
    fly('A',1200);
    assert(g.camera()==0&&g.x==46);
    shot("west");
    fly(0,3700);
    assert(g.paused);
    ui.press(Escape,0);
    assert(ui.page==Lake);

    rescue::Game full;
    full.landed=false;
    full.y=230;
    full.lower=true;
    for(int n=0;n<rescue::capacity;n++){
        full.x=full.sites[n];
        full.lower=true;
        for(int i=0;i<100;++i)full.advance(.02);
        assert(full.hook==n);
        full.lower=false;
        for(int i=0;i<60;++i)full.advance(.02);
        assert(full.aboard==n+1);
    }
    full.x=full.sites[6];
    full.lower=true;
    for(int i=0;i<100;++i)full.advance(.02);
    assert(!full.length&&full.hook<0&&full.aboard==6);
    ui.page=Rescue;
    g=full;
    g.lower=false;
    g.x=rescue::home;
    g.y=rescue::roof-2;
    g.rescued.fill(true);
    fly('S',1);
    fly('W',75);
    assert(g.unloading()&&g.aboard==2&&g.saved==0);
    shot("unloading");
    ui.press(Escape,0);
    auto positions=g.runners;
    fly(0,60);
    assert(g.runners==positions);
    ui.press(Enter,0);
    fly('W',60);
    assert(g.landed&&g.aboard==0&&g.saved>0&&g.saved<6&&g.rescued[0]);
    fly('W',80);
    assert(!g.landed&&g.saved==6&&!g.rescued[0]);
    g.boost=true;
    fly('A',90);
    assert(g.vx<-270&&g.pitch()<-.12);
    g.key('A',true);
    shot("boost");
    g.boost=false;
    fly('A',60);
    assert(std::abs(g.vx+rescue::cruise)<1&&std::abs(g.pitch())<.1);
    g.boost=true;
    fly('D',75);
    assert(g.vx>270&&g.pitch()>.12);
    fly(0,90);
    assert(std::abs(g.pitch())<.001);

    // Take the same pickup through a safe departure, a tap, and a full boost.
    g=rescue::Game{};
    // Isolate this swimmer from the trawler crossing the splash site.
    g.rescued[rescue::Game::trawler]=g.rescued[rescue::Game::trawler+1]=true;
    g.x=g.sites[3];
    g.y=220;
    g.landed=false;
    fly(' ',100);
    assert(g.hook==3);
    auto pickup=g;
    for(int dir:{-1,1}){
        int forward=dir<0?'A':'D',reverse=dir<0?'D':'A';
        g=pickup;
        g.lower=true; // Keep the rider on the line through the whole maneuver.
        fly(forward,60);
        assert(g.braced()&&g.hook==3);
        g.boost=true;
        fly(forward,75);
        assert(g.hook==3&&g.vx*dir>270);
        g.boost=false;
        fly(forward,45);
        fly(reverse,1);
        assert(g.hook<0&&g.tosses[3].vx*dir>0&&!g.braced());

        g=pickup;
        fly(forward,6);
        assert(g.vx*dir>20&&g.vx*dir<100);
        fly(reverse,1);
        assert(g.hook<0&&g.tosses[3].vx*dir>0);

        g=pickup;
        g.lower=true;
        fly(forward,65);
        fly(0,35);
        assert(!g.braced());
        fly(reverse,45);
        assert(g.hook==3);
    }
    g=pickup;
    fly('A',80);
    assert(g.aboard==1&&g.rescued[3]);
    g=pickup;
    g.boost=true;
    fly('A',15);
    g.boost=false;
    fly('A',65);
    assert(g.aboard==1&&g.rescued[3]);
    g=pickup;
    g.boost=true;
    fly('A',40);
    assert(g.hook<0&&g.aboard==0&&g.saved==0&&!g.rescued[3]);
    const auto& arc=g.tosses[3];
    assert(g.time<arc.impact&&g.sites[3]<pickup.sites[3]);
    assert(std::abs(arc.vertical(arc.impact-arc.start)-rescue::water)<.01);
    shot("tumble");
    ui.press(Escape,0);
    double frozen=g.time;
    fly(0,60);
    assert(g.time==frozen);
    ui.press(Enter,0);
    // Hover with the basket at the splash site. No pickup until resurfacing.
    g.x=g.sites[3];
    g.vx=g.angle=g.omega=0;
    g.lower=true;
    while(g.time<arc.impact+.2)g.advance(.01);
    shot("splash");
    while(g.time<arc.impact+.98)g.advance(.01);
    assert(g.hook<0&&!arc.available(g.time));
    g.advance(.04);
    assert(g.hook==3&&g.aboard==0);
    g.lower=false;
    fly(0,75);
    assert(g.rescued[3]&&g.aboard==1&&g.saved==0);
    g.boost=true;
    fly('D',90);
    assert(g.aboard==1);
    for(int side:{-1,1}){
        rescue::Toss edge;
        int destination=edge.launch(0,side<0?50:rescue::home-120,110,side*330);
        assert(destination>=50&&destination<=rescue::home-120);
    }
    using rescue::Game;
    // A fixed hover can intercept the raft, but the basket must be centered.
    g=Game{};
    g.landed=false;
    g.y=220;
    g.x=g.targetX(Game::raft)+17;
    double origin=g.targetX(Game::raft);
    fly(' ',90);
    assert(g.targetX(Game::raft)>origin+10&&g.hook==Game::raft);
    shot("raft");
    g.throwRider(-160);
    int splashSite=g.sites[Game::raft];
    fly(0,150);
    assert(g.vessel(Game::raft)<0&&g.targetX(Game::raft)==splashSite);
    g.x=splashSite;
    fly(' ',100);
    assert(g.hook==Game::raft);

    // The same contact fails from a hover and succeeds at deck speed.
    g=Game{};
    g.landed=false;
    g.y=220;
    g.x=g.targetX(Game::trawler);
    g.length=70;
    g.lower=true;
    g.advance(.01);
    assert(g.hook<0);
    g.vx=g.deck(Game::trawler).vx;
    g.advance(.01);
    assert(g.hook==Game::trawler);
    shot("trawler");

    // A thrown swimmer is reachable at water level in front of the hull.
    g=Game{};
    g.landed=false;
    g.y=220;
    g.sites[3]=g.x=g.deck(Game::ferry).x;
    g.tosses[3].impact=0;
    fly(' ',90);
    assert(g.hook==3);

    // Only the first visible pixel starts the timer. It runs offscreen
    // and freezes on pause. A rider already aboard stays there.
    g=Game{};
    g.landed=false;
    auto ship=g.deck(Game::ferry);
    g.x=ship.x+ship.halfWidth+lake::W/2;
    fly(0,120);
    assert(g.ferrySeen<0&&g.sink()==0);
    g.x-=1;
    fly(0,1);
    assert(g.ferrySeen>0);
    g.x=g.targetX(Game::ferry);
    g.y=220;
    fly(' ',100);
    fly(0,72);
    assert(g.aboard==1&&g.rescued[Game::ferry]);
    g.x=rescue::home;
    double frozenDepth=g.sink();
    ui.press(Escape,0);
    fly(0,120);
    assert(g.sink()==frozenDepth);
    ui.press(Enter,0);
    fly(0,2400);
    assert(!g.awash()&&g.sink()>33);
    double passengerX=g.targetX(Game::ferry+1);
    fly(0,180);
    assert(g.awash()&&g.vessel(Game::ferry+1)<0);
    assert(g.targetX(Game::ferry+1)==passengerX&&g.surface(Game::ferry+1)==rescue::water);
    g.x=passengerX;
    fly(0,900);
    assert(g.sink()==60&&g.aboard==1&&g.waiting(Game::ferry,int(g.sites.size()))==7);
    shot("afloat");
    fly(' ',100);
    assert(g.hook==Game::ferry+1);
    fly(0,72);
    assert(g.aboard==2);

    // Rescue everyone and deliver in three trips, leaving two ferry
    // passengers waiting on the lower deck after the first trip.
    g=Game{};
    auto lift=[&](int i,double x){
        g.landed=false;
        g.y=220;
        g.x=x;
        fly(' ',100);
        assert(g.hook==i);
        fly(0,72);
        assert(g.rescued[i]);
    };
    auto deliver=[&](){
        g.x=rescue::home;
        g.y=rescue::roof-2;
        fly('S',1);
        assert(g.unloading());
        fly(0,240);
        assert(g.landed&&!g.unloading());
    };
    shot("harbor");
    for(int i=Game::ferry;i<Game::ferry+6;++i)lift(i,g.targetX(i));
    assert(g.aboard==6&&g.sink()>12&&g.sink()<15);
    shot("ferry");
    deliver();
    assert(g.saved==6&&g.waiting(Game::ferry,int(g.sites.size()))==2);
    for(int i=Game::ferry+6;i<int(g.sites.size());++i)lift(i,g.targetX(i));
    for(int i=0;i<4;++i)lift(i,g.targetX(i));
    deliver();
    assert(g.saved==12&&g.sink()>0&&g.sink()<36);
    for(int i=4;i<Game::raft;++i)lift(i,g.targetX(i));
    for(int i=Game::raft;i<Game::ferry;++i){
        // Intercept at a turning point where the boat slows down.
        double frequency=i<Game::trawler?.24:.32;
        double turn=1.57079632679/frequency;
        while(turn<g.time+1.25)turn+=3.14159265359/frequency;
        while(g.time<turn-1.25)g.advance(.02);
        auto future=g;
        future.time=turn;
        lift(i,future.targetX(i));
    }
    deliver();
    assert(g.saved==18&&g.sink()==0&&g.ferrySeen<0&&g.sites==Game::initial);
    assert(g.waiting(0,int(g.sites.size()))==18);
}
