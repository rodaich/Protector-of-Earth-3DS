#include "../runtime/ben10/psp_v53.hpp"
#include <cassert>
#include <vector>
int main(){
 for(unsigned n=0;n<=2048;++n)for(unsigned mode=0;mode<3;++mode){
    unsigned b=65535-n;
    std::vector<std::uint16_t> v(3*n+1,65535);
    unsigned z=psp::v53::emit(v.data(),b,n,mode==1,mode==2),j=0;
    for(unsigned i=0;i+2<n;i+=mode?1:3){
        bool odd=mode==1&&(i&1);
        assert(v[j++]==b+(mode==2?0:i+odd));
        assert(v[j++]==b+i+1-odd);
        assert(v[j++]==b+i+2);
    }
    assert(j==z&&v[z]==65535);
 }
}
