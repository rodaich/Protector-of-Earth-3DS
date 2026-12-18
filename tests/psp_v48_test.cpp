#include "../runtime/ben10/psp_v48.hpp"
#include <cassert>
int main(){
    psp::v48::Pacer p;
    assert(!p.early(10,10));
    assert(!p.early(60,10));
    assert(!p.early(62,10));
    assert(p.early(64,10));
    psp::v48::Rate r;
    for(int i=0;i<100;++i)r.update(0);
    assert(r.hz()>=42777.f && r.reduction==12);
    for(int i=0;i<100;++i)r.update(3);
    assert(r.hz()==44100.f);
}
