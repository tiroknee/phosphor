#pragma once
#include "controller.hpp"
#include <cassert>

inline void testController(){
    using namespace lakeside;
    using Save=runtime::Controller::Save;
    runtime::Controller app(790);
    auto& ui=app.ui;
    constexpr std::time_t wall=1798747200;
    ui.prefs.value[Animation]=0;
    auto first=app.render(0,wall);
    assert(first.updated&&first.pixels&&first.cursor&&app.delay(0)==750);
    auto blink=app.render(750,wall);
    assert(!blink.updated&&!blink.cursor&&blink.pixels==first.pixels);
    assert(app.render(800,wall+60).updated);
    app.invalidate();
    assert(app.render(801,wall+60).updated);

    // Use a start between minute ticks to exercise redraws independently of the clock.
    auto start=wall+330;
    auto& agenda=ui.agenda;
    agenda.stamp=wall;
    agenda.days["20261231"]={{-1,wall+60,start,"ALL DAY"},{-2,wall+90,start,"CONTINUED"},
                             {725,start,start+600,"TEAM CALL"}};
    for(int lead:{5,10,15,30,0,1}){
        auto threshold=start-lead*60;
        agenda.stamp=threshold-1;
        assert(!app.reminder(threshold-1));
        assert(bool(app.reminder(threshold))==(lead!=0));
        if(!lead)assert(!app.reminder(start-1));
        ui.prefs.change(Reminder,1);
    }
    agenda.stamp=wall;
    app.render(810,start-301);
    assert(!app.reminding());
    auto five=app.render(820,start-300);
    assert(five.updated&&app.reminding()&&!five.cursor);
    app.press(' ',821);
    assert(ui.page==Lake);
    app.render(830,start-241);
    assert(app.render(840,start-240).updated);
    app.render(850,start-1);
    assert(app.reminding());
    assert(app.render(860,start).updated&&!app.reminding());
    agenda.days.begin()->second.push_back({730,start+300,start+600,"REVIEW"});
    agenda.failed=true;
    assert(!app.reminder(start));
    agenda.failed=false;
    app.render(870,start);
    assert(app.reminding());
    app.press(Escape,880);
    app.invalidate();
    app.render(890,start+60);
    assert(!app.reminding()&&ui.page==Lake);
    agenda={};

    app.advance(1000);
    app.press('G',1000);
    assert(app.grid&&!app.album());
    app.press('4',1000);
    app.press('W',1000);
    assert(!app.grid&&app.preview==4&&app.sky==1&&!app.album());
    app.press('0',1000);
    assert(!app.preview&&!app.sky&&app.album());
    app.press('A',1000);
    app.render(1000,wall);
    assert(app.delay(1000)<300);
    // Sleep and suspended browser time must not consume the preview.
    app.advance(30000,true);
    auto dim=app.render(30000,wall,true);
    assert(dim.brightness==64&&!dim.cursor);
    app.rebase(90000);
    app.advance(90001);
    app.render(90001,wall);
    assert(app.delay(90001)<300);
    app.advance(111600);
    app.render(111600,wall);
    assert(app.delay(111600)>300);

    app.press(' ',111600);
    for(char k:string("SETTINGS"))app.press(k,111600);
    app.press(Enter,111600);
    assert(ui.page==Preferences&&app.press(Right,111600)==Save::Preferences);
    assert(app.expire(300000)&&ui.page==Lake);
    app.advance(300000);
    app.press('W',300000);
    for(char k:string("RESCUE"))app.press(k,300000);
    app.press(Enter,300000);
    assert(ui.page==Rescue&&!app.sky&&!app.playing());
    app.press(Enter,300000);
    app.press('W',300000);
    assert(app.playing()&&ui.game.w);
    app.render(300000,wall);
    assert(app.delay(300000)==16);
    app.advance(300008);
    assert(!app.render(300008,wall).updated);
    app.advance(300016);
    assert(app.render(300016,wall).updated);
    app.release('W');
    assert(!ui.game.w);
    app.blur();
    assert(ui.game.paused&&!app.playing());
    auto t=ui.game.time;
    app.advance(301000);
    assert(ui.game.time==t);
    app.press(Escape,301000);
    assert(ui.page==Lake);
}
