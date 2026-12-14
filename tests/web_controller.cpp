// Run the native controller assertions and emit deterministic XRGB frames.
// The Makefile compares the two builds before any SDL or canvas conversion.
#include "test_controller.hpp"
#include <cstdio>

int main(){
    testController();
    runtime::Controller app(790);
    app.ui.prefs.value[lakeside::Animation]=0;
    auto emit=[&](){
        auto view=app.render(0,1798747200);
        constexpr size_t count=lake::W*lake::H;
        if(std::fwrite(view.pixels,sizeof(lake::Color),count,stdout)!=count)std::abort();
    };
    for(int scene=0;scene<lake::Rotate;scene++){
        app.ui.prefs.value[lakeside::Backdrop]=scene;
        app.press('5',0);
        emit();
    }
    app.press(' ',0);
    emit();
    for(char c:std::string("RESCUE"))app.press(c,0);
    app.press(lakeside::Enter,0);
    emit();
    app.press(lakeside::Enter,0);
    emit();
    return std::fflush(stdout)!=0;
}
