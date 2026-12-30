#include "psp_stratwad_pc_v1180.hpp"
#include <cassert>
int main(){
    psp::v1180::Census<5> c;
    c.decode(0x1000,3);assert(c.total==0);
    c.start();c.decode(0x1000,3);c.dispatch();c.decode(0x1004,7);c.dispatch();
    c.decode(0x1000,4);c.dispatch();c.decode(0x1008,9);c.dispatch();c.stop();
    assert(c.total==4&&c.accepted==4&&c.distinct==3&&c.dispatched==4&&c.missing_dispatch==0);
    unsigned changed=0,seq=0,other=0;for(const auto&r:c.rows){changed+=r.changed;seq+=r.sequential;other+=r.other;}
    assert(changed==1&&seq==1&&other==2);
    c.start();c.dispatch();c.decode(0x1000,3);c.stop();assert(c.unpaired_dispatch==1&&c.missing_dispatch==1);
}
