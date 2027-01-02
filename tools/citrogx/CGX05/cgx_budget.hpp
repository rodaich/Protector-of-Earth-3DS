#pragma once
// Independent submission profiler. A command-list submission is not a game frame.
#include <array>
#include <cstdint>
#include <cmath>
#include <limits>
#include <string>
namespace cgx05 {
struct Histogram {
    // Microsecond boundaries: 4, 8, 12, 16.667, 25, 33.333, 50 ms.
    static constexpr std::array<std::uint32_t,7> limits{4000,8000,12000,16667,25000,33333,50000};
    std::array<std::uint32_t,8> bins{};
    std::uint64_t sum{};std::uint32_t max{},samples{},invalid{};
    void sample(double ms){
        if(!std::isfinite(ms)||ms<0.0||ms>4294967.0){++invalid;return;}
        const auto us=static_cast<std::uint32_t>(ms*1000.0+0.5);
        ++samples;sum+=us;if(us>max)max=us;
        unsigned i=0;while(i<limits.size()&&us>=limits[i])++i;++bins[i];
    }
    std::string str(const char* key)const{
        std::string s=std::string(" ")+key+"_samples="+std::to_string(samples)+" "+key+"_invalid="+std::to_string(invalid)+" "+key+"_sum_us="+std::to_string(sum)+" "+key+"_max_us="+std::to_string(max)+" "+key+"_bins=";
        for(std::size_t i=0;i<bins.size();++i){if(i)s+=",";s+=std::to_string(bins[i]);}return s;
    }
};
struct Budget {
    bool pending{},open{};std::uint32_t begun{},ended{},unmatched{},begin_failures{};
    Histogram cpu,gpu,wait;
    // Queue timing belongs to the preceding submission, after the real fence.
    // A first begin or failed begin cannot create a queue sample.
    void begin(bool success,double wait_ms,double previous_gpu_ms){
        if(!success){++begin_failures;return;}
        if(open){++unmatched;return;}
        if(pending){gpu.sample(previous_gpu_ms);pending=false;}
        open=true;++begun;wait.sample(wait_ms);
    }
    void end(double cpu_ms){
        if(!open){++unmatched;return;}
        open=false;++ended;cpu.sample(cpu_ms);pending=true;
    }
    std::string report()const{
        return "submissions_begun="+std::to_string(begun)+" submissions_ended="+std::to_string(ended)+" queue_sample_pending="+std::to_string(pending)+" unmatched="+std::to_string(unmatched)+" begin_failures="+std::to_string(begin_failures)+cpu.str("cpu")+gpu.str("gpu_queue")+wait.str("fence")+" unit=submission_not_gameplay_frame";
    }
};
}
