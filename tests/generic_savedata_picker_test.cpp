#include "../platform/3ds-ben10/savedata_picker.hpp"
#include <cassert>
int main() {
    psp_compat::SavedataPicker p;
    auto step = [&](bool pending, std::size_t n, std::size_t initial,
                    bool up=false, bool down=false, bool a=false, bool b=false) {
        return p.step(pending,n,initial,up,down,a,b);
    };
    assert(!step(false,0,0).redraw);
    assert(!step(true,3,0,false,false,true).choice); // no opening-button leak
    assert(p.visible && p.focus == 0);
    assert(step(true,3,0,true).redraw && p.focus == 2);
    assert(step(true,3,0,false,true).redraw && p.focus == 0);
    assert(!step(true,3,0,true,true).redraw && p.focus == 0);
    assert(step(true,3,0,false,false,true).choice.value() == 0);
    assert(step(false,0,0).redraw && !p.visible);
    assert(step(true,4,2).redraw && p.focus == 2);
    assert(step(true,4,2,false,false,true,true).choice.value() == -1);
    step(false,0,0);
    assert(step(true,0,99).redraw && p.focus == 0);
    assert(!step(true,0,99,false,false,true).choice);
    assert(step(true,0,99,false,false,false,true).choice.value() == -1);
    step(false,0,0);
    assert(step(true,2,99).redraw && p.focus == 0);
}
