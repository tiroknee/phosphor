// Standalone layout study. Compile with c++ -std=c++17 lab/sound-rescue.cpp
// and redirect stdout to a PPM file.
#include "../src/core/lake.hpp"
#include <iostream>

int main(){
    lake::Frame f;
    f.landscape(18+37./60,0,lake::Seattle,.12);
    f.text("SCORE 001200",16,14,2);
    f.text("ABOARD 2/6",320,14,2,1,true);
    f.text("LOST 0/3",530,14,2);
    constexpr lake::Color white=0xc1ffdc, mint=0x77ffb3, teal=0x309972,
                          dark=0x105245, black=0x010907, amber=0xffad40;
    // Scale pixel boundaries together so adjacent cells stay flush.
    // Keep the winch at (315,188) while enlarging the aircraft to 70x28.
    auto aircraft=[&](int x,int y,int w,int h,lake::Color color){
        auto edge=[](int n){return (5*n+2)/4;};
        f.box(290+edge(x),163+edge(y),edge(x+w)-edge(x),edge(y+h)-edge(y),1,color);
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
    // Cable with a dark edge to keep it visible over the city lights.
    for(int y=188;y<=277;++y){
        int x=315+(y-188)/7;
        f.box(x-1,y,3,1,.9,black);
        f.box(x,y,1,1,1,white);
    }
    aircraft(0,3,45,1,white);
    aircraft(20,2,5,3,teal);
    aircraft(22,4,1,4,mint);
    aircraft(21,0,2,2,amber);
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
    sprite(324,277,{"   44","  3  3","44444444","3      3"," 3    3","  4444"});
    sprite(335,283,{"4","4  44"," 4 44"," 3433","  5534","  553","  33","  22"});
    for(int i:{-1,1}){
        for(int j=0;j<4;++j)
            f.box(337+i*(6+j*4)-3,291+j%2*2,6,1,.8-j*.15,mint);
    }
    f.box(334,291,8,1,1,white);
    f.bloom();
    for(int row=1;row<lake::H;row+=2)f.box(0,row,lake::W,1,.14,lake::bg);
    std::cout<<"P6\n640 360\n255\n";
    for(auto p:f.pixels)for(int shift:{16,8,0})std::cout.put(char(p>>shift));
}
