#include "cgx_budget.hpp"
#include <cassert>
#include <limits>
int main(){
    cgx05::Budget b;
    b.begin(true,0.0,99.0);assert(b.gpu.samples==0);
    b.end(8.0);assert(b.pending&&b.cpu.bins[2]==1);
    b.begin(false,0.0,90.0);assert(b.pending&&b.begin_failures==1&&b.gpu.samples==0);
    b.begin(true,9.0,16.667);assert(b.gpu.bins[4]==1&&!b.pending);
    b.end(33.333);assert(b.cpu.bins[6]==1);
    b.begin(true,0.1,50.0);assert(b.gpu.bins[7]==1&&b.gpu.samples==2);
    b.end(std::numeric_limits<double>::infinity());assert(b.cpu.invalid==1);
    b.begin(true,0.0,-1.0);assert(b.gpu.invalid==1);
    b.begin(true,0.0,7.0);assert(b.unmatched==1);
    b.end(0.1);b.end(0.0);assert(b.unmatched==2);
    for(unsigned i=0;i<100000;++i){b.begin(true,1.5,12.345);b.end(10.0);}
    assert(b.begun==100004&&b.ended==100004&&b.gpu.samples==100002&&b.cpu.samples==100003);
    assert(b.gpu.sum==16667+50000+100000ull*12345);
    assert(b.pending&&b.report().find("unit=submission_not_gameplay_frame")!=std::string::npos);
}
