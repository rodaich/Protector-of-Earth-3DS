#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
namespace psp::v1180 {
struct Row { std::uint32_t pc{},word{},visits{},changed{},sequential{},other{}; };
template<unsigned Bits=15> struct Census {
    static_assert(Bits>=4 && Bits<=18);
    static constexpr unsigned invalid=~0u;
    std::array<Row,1u<<Bits> rows{};
    std::uint64_t total{},accepted{},refused{},distinct{},dispatched{},unpaired_dispatch{},missing_dispatch{};
    unsigned prior=invalid;
    bool active{},pending{};
    static std::uint32_t hash(std::uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;return x;}
    void start(){active=true;prior=invalid;pending=false;}
    void stop(){if(pending)++missing_dispatch;pending=false;active=false;}
    void decode(std::uint32_t pc,std::uint32_t w){
        if(!active)return;
        ++total;
        if(pending)++missing_dispatch;
        pending=true;
        if(prior<rows.size() && rows[prior].visits){
            auto&r=rows[prior];
            if(pc==r.pc+4u)++r.sequential;else ++r.other;
        }
        prior=invalid;
        if(pc&3u){++refused;return;}
        auto index=hash(pc)&(rows.size()-1);
        for(unsigned probe=0;probe<32u;++probe,index=(index+1)&(rows.size()-1)){
            auto&r=rows[index];
            if(!r.visits){r={pc,w,1,0,0,0};++distinct;++accepted;prior=index;return;}
            if(r.pc==pc){if(r.visits==UINT32_MAX){++refused;return;}++r.visits;if(r.word!=w)++r.changed;++accepted;prior=index;return;}
        }
        ++refused;
    }
    void dispatch(){
        if(!active)return;
        if(!pending){++unpaired_dispatch;return;}
        ++dispatched;pending=false;
    }
    void write(FILE*f)const{
        std::fprintf(f,"PSP_STRATWAD_PC_V1180\nQ %llu %llu %llu %llu %llu %llu %llu\n",
           (unsigned long long)total,(unsigned long long)accepted,(unsigned long long)refused,
           (unsigned long long)distinct,(unsigned long long)dispatched,
           (unsigned long long)unpaired_dispatch,(unsigned long long)missing_dispatch);
        for(const auto&r:rows)if(r.visits)std::fprintf(f,"K %08x %08x %u %u %u %u\n",r.pc,r.word,r.visits,r.changed,r.sequential,r.other);
    }
};
inline Census<> census;
}
