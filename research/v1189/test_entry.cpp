#include "psp_vm_entry_delta_v1189.hpp"
#include <cassert>
int main(){
    psp::v1189::active=true;
    {
        psp::v1189::Scope s;
        s.entry();s.decode(0x1000,0x82000100);s.dispatch();
        s.decode(0x1004,0x81000000);s.dispatch();
        s.decode(0x100c,0x42000000);s.dispatch();
        s.entry();s.decode(0x2000,0x32000000);s.dispatch();
    }
    psp::v1189::active=false;
    assert(psp::v1189::decoded==4&&psp::v1189::accepted==4&&psp::v1189::dispatches==4);
    assert(psp::v1189::markers==2&&psp::v1189::entry_calls==2&&psp::v1189::finalized==2);
    assert(!psp::v1189::missing&&!psp::v1189::orphan);
    unsigned a=0,b=0;for(auto&r:psp::v1189::pcs){a+=r.d4;b+=r.d8;}
    assert(a==1&&b==1);
}
