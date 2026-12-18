#define PSP_GE_V47 1
#include "../runtime/ben10/psp_gpu_geometry_v38.hpp"
#include <cassert>
#include <memory>
#include <vector>
int main(){
    namespace s=psp::v35;
    auto c=std::make_unique<psp::v38::LargeGeometry>();
    std::vector<unsigned char> arena(s::expanded_bytes),raw(8193);
    c->begin_submission();
    for(unsigned count:{80,128,256}){
        unsigned stride=count==80?68:36;
        s::Key k{1,1,count,0,count==256?8192u:4096u};
        auto get=[&]{return c->get(k,raw.data(),arena.data(),stride,[&](auto p){
            std::memset(p,raw[k.size-1],count*stride);
        });};
        for(unsigned i=1;i<=4;++i){
            raw[k.size-1]=i;
            auto at=get();
            assert(at!=s::invalid && at%stride==0 && at+count*stride<=arena.size());
            assert(at==get() && arena[at]==i);
        }
        raw[k.size-1]=5;
        assert(get()==s::invalid);
        c->begin_submission();
        assert(get()!=s::invalid);
        k.size=8193;
        assert(get()==s::invalid);
    }
    assert(c->stats().hits==12 && c->stats().blocked==3);
}
