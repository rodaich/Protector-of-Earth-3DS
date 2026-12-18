#pragma once
#include <cstdint>
namespace psp::v48 {
struct Pacer {
    std::uint64_t deadline{};
    bool early(std::uint64_t now,std::uint64_t period){
        if(!deadline) deadline=now;
        else deadline+=period;
        if(now>deadline+period) deadline=now-period;
        return now<deadline;
    }
};
struct Rate {
    unsigned reduction{};
    bool update(unsigned busy) {
        auto old=reduction;
        if(!busy && reduction<12) ++reduction;
        else if(busy>=2 && reduction) --reduction;
        return old!=reduction;
    }
    float hz()const{return 44100.f*(1.f-0.0025f*reduction);}
};
}
