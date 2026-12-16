#pragma once
#include "lakeside.hpp"
#include <cassert>

inline void testRescue(){
    using namespace lakeside;
    UI ui;
    for(auto guess:{"RES","RESX","RESCUE2","RAMP","HELLO","RESCUE EXTRA"}){
        for(char c:string(guess))ui.press(c,10);
        assert(ui.input==guess&&!ui.moonPreview&&ui.artPreview==-1);
        ui.press(Enter,20);
        assert(ui.page==Lake&&ui.shake<0);
        assert(ui.expire(65)&&ui.shake>0);
        assert(ui.expire(290)&&!ui.shake&&ui.input.empty());
    }
    // Restart immediately, even before the shake finishes.
    for(char c:string("RES"))ui.press(c,10);
    ui.press(Enter,20);
    for(char c:string("RESCUE"))ui.press(c,30);
    assert(ui.input=="RESCUE"&&!ui.shake);
    ui.press(Enter,40);
    assert(ui.page==Rescue&&ui.game.stage==rescue::Stage::Select);
    ui.press(Escape,50);
    assert(ui.page==Lake&&ui.input.empty());
    for(char c:string("RES"))ui.press(c,100);
    assert(ui.page==Lake&&ui.input=="RES");
    ui.press(Escape,101);
    assert(ui.input.empty()&&ui.page==Lake);
    ui.press('R',102);
    assert(!ui.expire(10101)&&ui.expire(10102)&&ui.input.empty());
    ui.press('M',10104);
    assert(ui.input.empty()&&ui.moonPreview);
    for(char c:string("RESC"))ui.press(c,10105);
    ui.press(Erase,10106);
    for(char c:string("CUE"))ui.press(c,10107);
    assert(ui.input=="RESCUE"&&ui.page==Lake);
    ui.press(Enter,10108);
    assert(ui.page==Rescue&&ui.game.stage==rescue::Stage::Select);
    assert(ui.input.empty()&&!ui.moonPreview);
    ui.press(Escape,10109);
    assert(ui.page==Lake);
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
    assert(g.stage==rescue::Stage::Select);
    shot("modes");
    ui.press(Enter,0);
    assert(g.mode==rescue::Mode::Free&&g.stage==rescue::Stage::Play);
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
    g.boost=true;
    fly('A',1800);
    assert(g.camera()==0&&g.x==46);
    shot("west");
    fly('D',1800);
    assert(g.camera()==rescue::width-lake::W);
    shot("east");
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
        assert(destination>=rescue::westPad+125&&destination<=rescue::home-125);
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
    assert(g.survival[Game::raft].remaining<0);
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

    // Eagle Harbor is open water, including at the former rooftop.
    g=Game{};
    g.landed=false;
    g.x=3420;
    g.y=rescue::roof-2;
    g.aboard=1;
    fly('S',60);
    assert(!g.landed&&g.y>rescue::roof&&g.aboard==1);
    assert(rescue::nearest(g.x).x==rescue::westPad);
    assert(rescue::nearest(rescue::width/2+1).x==rescue::home);
    assert(rescue::stations[0].exitDir==-1&&rescue::stations[1].exitDir==1);
    for(auto station:rescue::stations){
        g=Game{};
        g.landed=false;
        g.x=station.x-station.exitDir*150;
        g.y=260;
        g.aboard=1;
        int toward=station.exitDir>0?'D':'A';
        fly(toward,40);
        assert(g.x==station.approach());
        fly('W',45);
        fly(toward,41);
        fly(0,48);
        fly('S',30);
        assert(g.unloading()&&g.landed);
        fly(0,35);
        assert(g.saved==0&&g.runners[0]>0);
        assert((g.runners[0]-g.x)*station.exitDir>0);
        assert((station.door()-g.runners[0])*station.exitDir>0);
        fly(0,95);
        assert(g.saved==1&&!g.unloading());
        fly('W',30);
        assert(!g.landed&&g.y<rescue::roof);
    }

    // Rescue everyone and deliver in four trips, leaving two ferry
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
    auto deliver=[&](int station){
        g.x=rescue::stations[station].x;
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
    deliver(1);
    assert(g.saved==6&&g.waiting(Game::ferry,int(g.sites.size()))==2);
    for(int i=Game::ferry+6;i<int(g.sites.size());++i)lift(i,g.targetX(i));
    for(int i=0;i<4;++i)lift(i,g.targetX(i));
    deliver(0);
    assert(g.saved==12&&g.sink()>0&&g.sink()<36);
    for(int i=4;i<10;++i)lift(i,g.targetX(i));
    deliver(1);
    assert(g.saved==18);
    for(int i=10;i<Game::raft;++i)lift(i,g.targetX(i));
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
    deliver(0);
    assert(g.saved==24&&g.sink()==0&&g.ferrySeen<0&&g.sites==Game::initial);
    assert(g.waiting(0,int(g.sites.size()))==24);
    using rescue::Stage;
    using rescue::Mode;
    using rescue::Impact;
    ui.press(Escape,0);
    ui.press('M',0);
    assert(g.stage==Stage::Select);
    ui.press('S',0);
    assert(g.mode==Mode::Arcade);
    ui.press('1',0);
    assert(g.mode==Mode::Free);
    ui.press('2',0);
    ui.press(Enter,0);
    assert(g.mode==Mode::Arcade&&g.saved==0&&g.landed);
    fly('W',30);
    fly('A',84);
    fly(0,60);
    fly('S',90);
    assert(g.impact==Impact::Water&&g.stage==Stage::Crash);
    shot("water");
    fly('W',120);
    assert(g.stage==Stage::Over&&!g.active());
    assert(!g.missionComplete());
    shot("over");
    ui.press(Enter,0);
    assert(g.active()&&g.mode==Mode::Arcade&&g.landed&&g.time==0);
    fly('W',30);
    fly('S',45);
    assert(g.impact==Impact::Landing);
    fly(0,120);
    ui.press('M',0);
    assert(g.stage==Stage::Select&&g.mode==Mode::Arcade);
    ui.press(Escape,0);
    assert(ui.page==Lake);
    ui.page=Rescue;

    auto approach=[&](double x,double y){
        g.start(Mode::Arcade);
        g.landed=false;
        g.x=x;
        g.y=y;
    };
    for(auto station:rescue::stations){
        approach(station.x,209);
        g.aboard=1;
        fly('S',6);
        fly(0,18);
        assert(g.landed&&g.unloading());
        fly(0,120);
        assert(g.saved==1);
        fly('W',20);
        assert(!g.landed&&g.active());
        approach(station.approach()-station.exitDir*12,254);
        fly(station.exitDir<0?'A':'D',32);
        assert(g.impact==Impact::Wall);
        approach(station.x,213);
        g.vx=95;
        g.vy=65;
        fly(0,3);
        assert(g.impact==Impact::Landing);
    }
    for(int v:{Game::raft,Game::trawler,Game::ferry}){
        g.start(Mode::Arcade);
        auto boat=g.deck(v);
        approach(boat.x,boat.y-8);
        fly('S',12);
        assert(g.impact==Impact::Vessel);
    }
    approach(Game::wreck,293);
    fly('S',12);
    assert(g.impact==Impact::Vessel);
    // Cross the background roadway westbound, land, then fly east
    // through the truss. Keep bird traffic out of this flight.
    approach(1760,180);
    g.birds.cooldown=1000;
    g.aboard=1;
    g.rescued[0]=true;
    fly('A',600);
    fly(0,60);
    assert(g.impact==Impact::None&&std::abs(g.x-rescue::westPad)<2);
    fly('S',19);
    fly(0,150);
    assert(g.landed&&g.saved==1&&!g.unloading());
    fly('W',31);
    fly('D',600);
    assert(g.x>1600&&g.active()&&g.impact==Impact::None);
    // An arcade pickup below the bridge must remain possible.
    approach(630,225);
    fly(' ',90);
    assert(g.hook==11&&g.impact==Impact::None);
    fly(0,75);
    assert(g.aboard==1);
    // A fully submerged ferry has no residual collision surface.
    approach(g.deck(Game::ferry).x,284);
    g.ferrySeen=0;
    g.time=65;
    fly(0,1);
    assert(g.impact==Impact::None);
    g.start(Mode::Free);
    g.landed=false;
    g.x=900;
    fly('S',90);
    assert(g.impact==Impact::None&&g.active());
    // Force both species from both edges. Even the tips of the nearest
    // wings must be outside the viewport when the formation is created.
    for(int dir:{-1,1})for(bool geese:{false,true}){
        rescue::Flock flock;
        flock.spawn(2000,dir,geese);
        assert(flock.count==(geese?5:1));
        lake::Frame empty;
        auto untouched=empty.pixels;
        rescue::drawBirds(empty,flock,2000);
        assert(empty.pixels==untouched);
        for(int i=0;i<flock.count;++i){
            double x=flock.position(i).x-2000;
            assert(dir>0?x+flock.span()<0:x-flock.span()>=lake::W);
        }
        bool entered=false;
        for(int tick=0;tick<7000&&flock.count;++tick){
            auto before=flock;
            flock.advance(.02);
            for(int i=0;i<before.count;++i){
                double x=before.position(i).x-2000;
                if(x+before.span()>=0&&x-before.span()<lake::W){
                    assert(flock.count==before.count);
                    entered=true;
                }
            }
        }
        assert(entered&&!flock.count);
        assert(dir>0?flock.lead>rescue::width:flock.lead<0);
    }
    for(int pos:{90,4500,rescue::home})for(int dir:{-1,1}){
        approach(pos,102);
        g.birds.cooldown=0;
        g.vx=dir*rescue::fast;
        g.boost=true;
        g.key(dir>0?'D':'A',true);
        g.advance(.1);
        assert(g.birds.flocks[0].count);
        for(int i=0;i<g.birds.flocks[0].count;++i){
            double x=g.birds.flocks[0].position(i).x-g.camera();
            assert(x+g.birds.flocks[0].span()<0||x-g.birds.flocks[0].span()>=lake::W);
        }
    }
    // Pass the same formation, leave it well behind, then turn and catch it.
    for(int dir:{-1,1}){
        g.start(Mode::Free);
        g.landed=false;
        g.x=4200;
        g.boost=true;
        auto& flock=g.birds.flocks[0];
        flock.spawn(g.camera(),dir,true);
        double start=flock.lead;
        g.y=flock.altitude+10;
        fly(dir>0?'A':'D',210);
        assert(flock.count==5&&flock.scatter>0);
        assert(dir*(flock.lead-g.x)>600);
        fly(dir>0?'D':'A',230);
        assert(flock.count==5&&std::abs(flock.lead-g.x)<180);
        assert(std::abs(flock.lead-start-dir*62*g.time)<.01);
        assert(g.birds.flocks[1].count>0);
    }
    for(auto mode:{Mode::Free,Mode::Arcade}){
        g.start(mode);
        g.x=4500;
        g.landed=false;
        g.birds.flocks[0].spawn(g.camera(),1,true);
        g.y=g.birds.flocks[0].altitude+10;
        fly(0,240);
        shot(mode==Mode::Free?"flock-free":"flock-arcade");
        auto before=g.birds.flocks[0].position(0);
        g.pause();
        fly(0,60);
        assert(g.birds.flocks[0].position(0).x==before.x&&g.birds.flocks[0].position(0).y==before.y);
        ui.press(Enter,0);
        fly(0,135);
        if(mode==Mode::Arcade){
            assert(g.impact==Impact::Bird&&g.birdHits.size()==1);
            auto& flock=g.birds.flocks[0];
            assert(flock.struck==1);
            auto survivor=flock.position(1);
            fly(0,15);
            assert(flock.position(1).x>survivor.x);
            assert(flock.struck==1);
            shot("feathers");
            fly(0,120);
            shot("bird-strike");
        }else assert(g.birds.flocks[0].scatter>0&&g.impact==Impact::None);
    }
    approach(4500,110);
    g.birds.flocks[0].spawn(g.camera(),-1,false);
    g.length=90;
    g.lower=true;
    g.birds.flocks[0].altitude=187;
    fly(0,360);
    assert(g.impact==Impact::None);

    // Fly the whole route above the activation zone. The fishing boat
    // still sinks on schedule, even with no countdowns running.
    approach(rescue::home,100);
    g.birds.cooldown=1000;
    g.boost=true;
    fly('A',1390);
    fly(0,41*60);
    assert(g.scouting()&&g.boatSink()==1&&g.lost==0&&g.stage==Stage::Play);
    for(const auto& timer:g.survival)assert(timer.remaining<0);
    g.x=g.targetX(Game::trawler);
    g.y=rescue::water-lake::H/2-1;
    fly(0,1);
    assert(!g.ticking(Game::trawler));
    ++g.y;
    fly(0,1);
    assert(g.ticking(Game::trawler)&&g.ticking(Game::trawler+1));
    g.y=100;
    fly(0,60);
    assert(g.survival[Game::trawler].remaining<59.1);

    // The initial pad is safe. A wreck pair shares the second slot.
    g.start(Mode::Arcade);
    g.birds.cooldown=1000;
    fly(0,120);
    assert(g.survival[0].remaining<0);
    fly('W',30);
    assert(g.survival[0].remaining<0);
    g.x=g.targetX(0)+161;
    fly(0,1);
    assert(g.survival[0].remaining<0);
    g.x-=1;
    fly(0,20);
    assert(g.survival[0].remaining>59&&g.survival[0].remaining<60);
    g.x=Game::wreck;
    fly(0,60);
    assert(g.ticking(1)&&g.ticking(2)&&!g.ticking(Game::raft));
    g.x=6260;
    fly(0,60);
    assert(!g.ticking(3)&&g.survival[0].remaining<58);
    g.pause();
    double beforePause=g.survival[0].remaining;
    fly(0,60);
    assert(g.survival[0].remaining==beforePause);
    ui.press(Enter,0);
    g.x=Game::wreck;
    fly(0,3000);
    shot("urgent");
    fly(0,390);
    g.idle=0;
    fly(0,72);
    assert(g.lost==1&&g.resolved(0)&&!g.rescued[0]&&!g.ticking(3));
    fly(0,90);
    assert(g.lost==3&&g.stage==Stage::Over&&g.impact==Impact::None);
    assert(!g.missionComplete());
    shot("lost");
    ui.press(Enter,0);
    assert(g.lost==0&&g.stage==Stage::Play&&!g.resolved(0));

    // A last-second pickup gets a fresh minute only after resurfacing.
    approach(Game::initial[0],230);
    fly(' ',72);
    assert(g.hook==0);
    g.survival[0].remaining=2;
    fly(' ',60);
    assert(g.survival[0].remaining==2);
    g.throwRider(120);
    fly(0,45);
    assert(!g.ticking(0)&&g.survival[0].remaining==60);
    fly(0,90);
    assert(g.ticking(0)&&g.survival[0].remaining<60&&g.survival[0].remaining>59);
    g.survival[0].remaining=.1;
    fly(0,20);
    assert(g.lost==1);
    shot("bubbles");
    g.x=g.targetX(0);
    fly(' ',90);
    assert(g.hook==-1);
    // A second spill resets only this rider, even from an untimed raft.
    approach(6710,220);
    g.hook=Game::raft;
    g.throwRider(120);
    fly(0,125);
    assert(g.ticking(Game::raft)&&g.survival[Game::raft].remaining>59);
    double other=g.survival[Game::raft+1].remaining;
    assert(other>117);
    g.hook=Game::raft;
    g.throwRider(-120);
    assert(g.survival[Game::raft].remaining==60&&g.survival[Game::raft+1].remaining==other);
    approach(6600,160);
    fly(0,60);
    assert(g.survival[Game::raft].remaining>119);
    g.x=1200;
    fly(0,60);
    assert(g.survival[Game::trawler].remaining>89);
    g.landed=true;
    g.x=rescue::home;
    g.aboard=2;
    fly(0,60);
    assert(g.unloading()&&g.survival[Game::trawler].remaining<89);

    // The ferry sinks offscreen. A full load can make the round trip
    // from the ferry to Seattle before the remaining swimmers expire.
    approach(3970,160);
    fly(0,1);
    g.y=100;
    g.birds.cooldown=1000;
    fly(0,44*60);
    assert(!g.awash()&&!g.ticking(Game::ferry));
    g.aboard=rescue::capacity;
    for(int i=0;i<g.aboard;++i)g.rescued[Game::ferry+i]=true;
    g.boost=true;
    fly('D',785);
    fly(0,60);
    assert(g.awash()&&g.ticking(23)&&g.survival[23].remaining<48);
    fly('S',63);
    fly(0,270);
    assert(g.landed&&g.saved==6);
    fly('W',62);
    fly('A',785);
    fly(0,60);
    assert(std::abs(g.x-3970)<10&&g.survival[23].remaining>24&&g.lost==0);
    g.rescued.fill(true);
    g.rescued[23]=false;
    g.survival[23].remaining=.05;
    fly(0,10);
    assert(g.lost==1&&g.stage==Stage::Complete&&g.saved==6);
    ui.press(Enter,0);
    assert(g.level==2&&g.lost==0&&!g.resolved(23)&&!g.resolved(0)&&g.saved==6);
    g.start(Mode::Free);
    g.landed=false;
    g.x=Game::wreck;
    g.y=100;
    fly(0,2400);
    g.idle=0;
    fly(0,2400);
    assert(g.lost==0&&g.survival[1].remaining<0);

    // A real pickup locks the displayed seconds, but pays only at the door.
    approach(Game::initial[0],230);
    fly(' ',72);
    assert(g.hook==0);
    int seconds=int(std::ceil(g.survival[0].remaining));
    fly(0,75);
    assert(g.aboard==1&&g.score==0);
    g.landed=true;
    g.x=rescue::home;
    fly(0,45);
    assert(g.score==0&&g.unloading());
    fly(0,50);
    assert(g.score==100+seconds&&g.saved==1);
    shot("points");

    // The ferry bonus waits for the last runner, even across flights.
    g.start(Mode::Arcade);
    for(int i=Game::ferry;i<24;++i){
        g.survival[i].remaining=12.2;
        g.passengers[g.aboard++]=i;
        g.rescued[i]=true;
        if(g.aboard==6)fly(0,240);
    }
    assert(g.score==6*113&&!g.groupBonus);
    fly(0,92);
    assert(g.score==7*113&&!g.groupBonus);
    fly(0,25);
    assert(g.score==8*113+250&&g.groupBonus);
    shot("group");
    g.crash(Impact::Water);
    fly(0,120);
    assert(g.entering(ui.scores));
    auto path=fs::path("build/rescue-test-scores");
    ui.scores.file=path;
    for(char c:std::string("MAX"))ui.press(c,0);
    ui.press(Erase,0);
    ui.press(Enter,0);
    assert(g.initials=="MA"&&!g.showScores);
    shot("initials");
    ui.press('C',0);
    ui.press(Enter,0);
    assert(g.showScores&&!ui.scores.saveFailed);
    rescue::HighScores reloaded;
    reloaded.load(path);
    assert(reloaded.rows[0].name=="MAC"&&reloaded.rows[0].points==g.score);
    assert(reloaded.insert("BAD!",10000)==-1&&reloaded.rank(0)==-1);
    for(int pts:{800,1300,200,900,100})reloaded.insert("ABC",pts);
    assert(reloaded.rows[4].points==200&&reloaded.rank(200)==-1);
    assert(reloaded.rank(900)==3);
    shot("scores");
    ui.press(Escape,0);
    assert(!g.showScores&&!g.entering(ui.scores));
    ui.press(Tab,0);
    ui.press(Enter,0);
    assert(g.score==0&&g.active()&&ui.scores.rows[0].points==1154);
    g.deliver(1);
    g.crash(Impact::Bird);
    fly(0,120);
    ui.press(Escape,0);
    assert(!g.entering(ui.scores)&&ui.scores.rows[1].points==0);
    ui.press('M',0);
    ui.press(Tab,0);
    assert(g.showScores&&g.stage==Stage::Select);
    ui.press(Escape,0);
    ui.press('1',0);
    ui.press(Enter,0);
    g.deliver(1);
    g.deliver(2);
    assert(g.saved==2&&g.score==0&&!g.groupBonus);

    // Completion waits for the last runner, pays once and freezes the world.
    g.start(Mode::Arcade);
    g.birds.seed=42;
    g.rescued.fill(true);
    g.delivered.fill(true);
    g.delivered[0]=false;
    g.aboard=1;
    g.saved=23;
    g.score=4000;
    g.x=rescue::westPad;
    fly(0,60);
    assert(g.stage==Stage::Play&&g.saved==23);
    fly(0,60);
    assert(g.stage==Stage::Complete&&g.saved==24&&g.score==5100);
    double done=g.time;
    fly('W',120);
    assert(g.time==done&&g.score==5100);
    shot("perfect");
    ui.press(Enter,0);
    assert(g.landed&&g.level==2&&g.saved==24&&g.score==5100&&g.levelSaved()==0);
    assert(g.x==rescue::westPad&&!g.left&&!g.w&&!g.launched&&g.ferrySeen<0);
    assert(g.sites!=Game::initial&&g.incidentLimit()==2);
    assert(g.sites[1]==g.wreckX+44&&g.sites[2]==g.wreckX-44);
    g.x=g.wreckX;
    g.y=293;
    assert(g.hazard()==Impact::Vessel);
    g.saved+=22;
    g.lost=2;
    g.rescued.fill(true);
    g.nextRound();
    assert(!g.perfect()&&g.score==5100);
    shot("forgiven");
    ui.press(Enter,0);
    assert(g.level==3&&g.lost==1&&g.incidentLimit()==2);
    g.rescued.fill(true);
    g.saved+=24;
    g.nextRound();
    assert(g.perfect()&&g.score==6100);
    ui.press(Enter,0);
    assert(g.level==4&&g.lost==0&&g.incidentLimit()==2);
    g.rescued.fill(true);
    g.saved+=24;
    g.nextRound();
    ui.press(Escape,0);
    assert(g.stage==Stage::Over&&g.entering(ui.scores));
    assert(g.missionComplete());
    ui.press(Escape,0);
    ui.press(Enter,0);
    assert(g.level==1&&g.score==0&&g.saved==0&&g.sites==Game::initial);

    // Sweep randomized layouts. Allow room for the entire moving hull,
    // and keep the bridge and both hospitals accessible.
    for(int seed=1;seed<=200;++seed){
        g.start(Mode::Arcade);
        g.birds.seed=seed;
        for(int level=2;level<=14;++level){
            g.stage=Stage::Complete;
            g.continueShift();
            assert(g.level==level&&g.ferryX>2800&&g.ferryX<4800);
            std::vector<std::pair<int,int>> areas={{g.wreckX,50},{g.trawlerX,190},
                {g.raftX,80},{g.ferryX,100}};
            for(auto area:areas)assert(area.first-area.second>1200);
            for(int i=0;i<Game::raft;++i)if(i!=1&&i!=2)areas.push_back({g.sites[i],10});
            for(int i=0;i<int(areas.size());++i){
                auto [x,r]=areas[i];
                assert(x-r>240&&x+r<rescue::home-125);
                for(int j=0;j<i;++j)assert(std::abs(x-areas[j].first)>r+areas[j].second);
            }
            assert(g.incidentLimit()==(level<7?2:3));
            {
                g.x=g.ferryX;
                g.y=160;
                g.landed=false;
                g.advance(.05);
                assert(g.ferrySeen>=0&&g.survival[Game::ferry].remaining==60);
                // Sweep both sides of the ferry to activate each swimmer.
                g.x-=60;
                g.advance(.05);
                g.x+=120;
                g.advance(.05);
                g.x=g.ferryX;
                int swimmers=0;
                for(int i=0;i<Game::raft;++i)if(g.ticking(i))++swimmers;
                assert(swimmers==(level<8?0:level<13?1:2));
                if(seed==1&&level==13)shot("busy");
            }
        }
    }
    for(int level=1;level<=18;++level){
        rescue::BirdTraffic traffic;
        traffic.update(8,2000,2320,120,0,true,false,level);
        assert(traffic.cooldown-int((traffic.seed>>8)%10)==(level<3?16:level<9?13:9));
        g.start(Mode::Arcade);
        g.level=level;
        bool night=level==5||level==11||level==17;
        // A lighting preview cannot change a level's scoring rules.
        ui.press(night?'1':'5',0);
        g.score=100;
        g.survival[0].remaining=13;
        for(int i=0;i<24;++i)g.deliver(i);
        assert(g.score==100+(night?4266:3413));
        g.rescued.fill(true);
        g.nextRound();
        assert(g.score==100+(night?5516:4413));
        g.continueShift();
        assert(g.nightBase==0&&g.score==100+(night?5516:4413));
    }

    // Distress signals use simulation time and originate at the vessel.
    for(int v:{Game::raft,Game::trawler,Game::ferry}){
        approach(g.deck(v).x,110);
        g.x=g.deck(v).x;
        g.birds.cooldown=1000;
        fly(0,60);
        auto& flare=g.flares[(v-Game::raft)/2];
        assert(flare.start>0&&std::abs(flare.x-g.deck(v).x)<80);
        double first=flare.start;
        g.pause();
        double frozen=g.time;
        fly(0,60);
        assert(g.time==frozen);
        ui.press(Enter,0);
        fly(0,14*60);
        assert(flare.start>first);
        double last=flare.start;
        for(int i=v;i<Game::incidentEnd(v);++i)g.rescued[i]=true;
        fly(0,14*60);
        assert(flare.start==last);
    }
    approach(2100,160);
    g.birds.cooldown=1000;
    fly(0,60);
    assert(g.trawlerSeen<0);
    g.x=1200;
    fly(0,60);
    assert(g.trawlerSeen>0);
    g.x=2100;
    fly(0,29*60+15);
    int crew=Game::trawler;
    assert(g.tosses[crew].jumping&&g.vessel(crew+1)==crew);
    assert(g.tosses[crew].impact>g.time&&g.deck(crew).vx==0);
    g.x=g.deck(crew).x;
    shot("abandon");
    double frozenTimer=g.survival[crew].remaining;
    fly(0,60);
    assert(g.survival[crew].remaining==frozenTimer);
    fly(0,120);
    assert(g.vessel(crew+1)<0&&g.ticking(crew)&&g.ticking(crew+1));
    assert(g.targetX(crew)<g.x-50&&g.targetX(crew+1)>g.x+50);
    assert(g.survival[crew].remaining<60&&g.survival[crew].remaining>57);
    fly(0,420);
    assert(g.boatSink()==1);
    g.y=297;
    assert(g.hazard()==Impact::None);
    g.y=230;
    for(int i=crew;i<crew+2;++i){
        g.x=g.targetX(i);
        fly(' ',80);
        assert(g.hook==i);
        fly(0,75);
        assert(g.rescued[i]);
    }
    g.x=rescue::westPad;
    g.landed=true;
    fly(0,130);
    assert(g.saved==2&&g.groupBonus&&g.score>450);
    // An attached rider and a boarded one must never jump.
    g.start(Mode::Free);
    g.time=32;
    g.trawlerSeen=1;
    g.hook=crew;
    g.rescued[crew+1]=true;
    g.updateVessels();
    assert(g.tosses[crew].impact<0&&g.tosses[crew+1].impact<0);
    g.hook=-1;
    g.rescued[crew]=true;
    g.rescued.fill(true);
    g.nextRound();
    assert(g.trawlerSeen<0&&g.boatSink()==0&&g.flares[1].start<0);

    // Lighting follows the level, without changing the simulation. Render
    // identical flight positions to check every sky and cache transition.
    auto renderFlight=[&](){
        Screen frame;
        frame.render({},ui);
        return frame.pixels;
    };
    g.start(Mode::Free);
    auto practice=renderFlight();
    approach(7350,149);
    g.time=1.25;
    g.length=60;
    g.angle=.20;
    auto day=renderFlight();
    std::array<lake::Color,6> samples{};
    for(int level=1;level<=6;++level){
        g.level=level;
        assert(rescue::skyIndex(g)==level-1);
        auto pixels=renderFlight();
        auto sky=pixels[98*lake::W+205];
        for(int k=0;k<level-1;++k)assert(samples[k]!=sky);
        samples[level-1]=sky;
        assert(g.time==1.25&&g.y==149&&g.angle==.20);
        if(level==5){
            assert(renderFlight()==pixels);
            g.pause();
            auto paused=renderFlight();
            fly(0,60);
            assert(renderFlight()==paused);
            ui.press(Enter,0);
            assert(renderFlight()==pixels);
            shot("night");
        }
    }
    g.level=7;
    g.weatherPreview=0; // Compare like weather across lighting cycles.
    auto nextDay=renderFlight();
    // The HUD now reads LEVEL 7. Compare the scene below it.
    assert(std::equal(day.begin()+90*lake::W,day.end(),nextDay.begin()+90*lake::W));
    g.start(Mode::Free);
    assert(renderFlight()==practice);

    // The beam follows the winch and stops at the pad when overhead.
    lake::Frame beam;
    g.landed=false;
    g.x=3970;
    g.y=170;
    g.angle=.3;
    rescue::searchlight(beam,g,g.camera(),1);
    assert(beam.pixels[rescue::water*lake::W+363]!=lake::bg);
    assert(beam.pixels[rescue::water*lake::W+320]==lake::bg);
    lake::Frame pad;
    g.x=rescue::westPad;
    g.angle=0;
    rescue::searchlight(pad,g,g.camera(),1);
    assert(pad.pixels[rescue::roof*lake::W+rescue::westPad]!=lake::bg);
    assert(pad.pixels[rescue::water*lake::W+rescue::westPad]==lake::bg);

    // Compare just the survivor layer. Ripples and final warnings must
    // not light up the water outside the beam and give away the target.
    for(int person:{0,Game::ferry}){
        approach(3970,200);
        g.rescued.fill(true);
        g.rescued[person]=false;
        g.time=.3;
        g.survival[person].remaining=5;
        g.x=g.targetX(person);
        auto brightest=[&](int level){
            g.level=level;
            lake::Frame people;
            rescue::swimmers(people,g,g.camera());
            int peak=0;
            for(auto pixel:people.pixels)peak=std::max(peak,int((pixel>>8)&255));
            return peak;
        };
        assert(brightest(5)==255);
        g.x+=100;
        assert(brightest(5)<60);
        assert(brightest(4)>60&&brightest(4)<220);
        assert(brightest(1)==255);
        g.x=g.targetX(person)+30;
        assert(brightest(5)<60);
        g.angle=std::atan(-30./(g.surface(person)-g.y-2));
        assert(brightest(5)==255);
        g.landed=true;
        assert(brightest(5)<60);
    }

    for(auto mode:{Mode::Free,Mode::Arcade}){
        g.start(mode);
        g.level=3;
        auto normal=renderFlight();
        for(int k='1';k<='6';++k){
            ui.press(k,0);
            assert(rescue::skyIndex(g)==k-'1'&&g.level==3&&g.mode==mode);
        }
        ui.press(Escape,0);
        ui.press('5',0);
        assert(g.paused&&rescue::skyIndex(g)==4);
        ui.press(Enter,0);
        ui.press('0',0);
        assert(renderFlight()==normal);
    }

    // Fog has no drift. A shared signed wind drives both the flight model
    // and the clock precipitation layer, even during weather previews.
    for(int level=1;level<=24;++level){
        g.start(Mode::Arcade);
        g.level=level;
        auto air=g.forecast().air;
        if((level-1)%6>=3)assert(air.sky==effects::Clear&&air.wind==0);
        if(air.sky==effects::Fog)assert(air.wind==0);
    }
    approach(4100,170);
    g.birds.cooldown=1000;
    for(int i=1;i<=6;++i){
        ui.press('V',0);
        assert(g.weatherPreview==i%6);
        auto air=g.forecast().air;
        if(air.sky==effects::Fog)assert(!air.wind);
        g.x=4100;
        g.vx=g.angle=g.omega=0;
        g.length=60;
        fly(' ',75);
        if(air.wind){
            assert((g.x-4100)*air.wind>8&&g.angle*air.wind>0);
        }else assert(g.x==4100&&g.angle==0);
        if(air.sky==effects::Rain||air.sky==effects::Storm){
            assert(air.count>0);
            if(i==4)assert(air.wind<0);
            if(i==5)assert(air.wind>0);
        }
        g.pause();
        auto frozenWeather=renderFlight();
        fly(0,30);
        assert(frozenWeather==renderFlight());
        ui.press(Enter,0);
    }
    ui.press('0',0);
    assert(g.weatherPreview==-1&&g.forecast().air.sky==effects::Clear);
    for(int level:{3,8,9}){
        // Start upwind. A pilot can still catch and board a swimmer.
        approach(Game::initial[0],230);
        g.level=level;
        g.x-=28*g.forecast().air.wind;
        fly(' ',80);
        assert(g.hook==0);
        fly(0,80);
        assert(g.aboard==1);
        approach(rescue::home,209);
        g.level=level;
        fly('S',6);
        fly(0,24);
        assert(g.landed&&g.impact==Impact::None);
        double padX=g.x;
        fly(0,60);
        assert(g.x==padX);
    }

    // A flare remains visible without changing fog or survivor visibility.
    approach(4150,164);
    g.weatherPreview=3;
    g.time=1;
    auto fogLayer=[&](){
        lake::Frame frame;
        rescue::weatherLayer(frame,g,g.camera());
        rescue::swimmers(frame,g,g.camera());
        return frame.pixels;
    };
    auto mist=fogLayer();
    g.flares[2]={1,3970,260};
    assert(fogLayer()==mist);
    lake::Frame signal;
    auto blank=signal.pixels;
    rescue::distressFlare(signal,g.flares[2],g.time,g.camera(),1.6);
    assert(signal.pixels!=blank);

    // Basket contact alone gives no Hope. Boarding helps nearby people
    // across incident boundaries, but never changes the rider's own score.
    approach(Game::initial[1],230);
    g.sites[3]=int(g.x)+160;
    g.sites[4]=int(g.x)-161;
    g.survival[3].remaining=20;
    g.survival[4].remaining=20;
    g.survival[1].remaining=g.survival[2].remaining=40;
    fly(' ',80);
    assert(g.hook==1&&g.survival[2].hopeSeconds==0);
    double riderTime=g.survival[1].remaining;
    fly(0,75);
    assert(g.aboard==1&&g.survival[1].remaining==riderTime);
    assert(g.survival[2].hopeSeconds==15&&g.survival[3].hopeSeconds==15);
    assert(g.survival[4].hopeSeconds==0&&g.survival[0].remaining<0);
    assert(std::abs(g.survival[2].remaining-(55-g.time))<1e-6);
    shot("hope");
    g.survival[2].remaining=86;
    g.survival[3].remaining=10;
    g.hook=4;
    g.advance(.01);
    assert(g.survival[2].remaining<=90&&g.survival[2].hopeSeconds==4);
    assert(g.survival[3].remaining>24&&g.survival[3].remaining<=25);
    approach(6710,210);
    g.survival[Game::raft].remaining=110;
    g.hook=Game::raft+1;
    g.advance(.01);
    assert(g.survival[Game::raft].remaining>124);
    approach(Game::initial[1],230);
    g.survival[2].remaining=10;
    g.hook=1;
    g.throwRider(120);
    assert(g.survival[2].remaining==10&&g.survival[2].hopeSeconds==0);
    g.survival[1].remaining=.01;
    g.tosses[1]={};
    g.advance(.05);
    assert(g.lost==1&&g.survival[2].remaining<10&&g.survival[2].hopeSeconds==0);
}
