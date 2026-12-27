#include <iostream>
#include "../../../src/fleet/DemoChoreography.h"
int main(){bfcs::DemoChoreography plan;for(uint32_t t=0;t<=plan.duration();t+=150){uint32_t local;std::cout<<t<<' '<<unsigned(plan.locate(t,local));for(int r=0;r<4;++r){auto f=plan.frame(r,t);std::cout<<' '<<unsigned(f.brightness);for(auto p:f.pixels)std::cout<<' '<<unsigned(p);}std::cout<<'\n';}}
