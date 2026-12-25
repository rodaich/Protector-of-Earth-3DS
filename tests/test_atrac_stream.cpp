#include "../runtime/ben10/psp_atrac_stream.hpp"
#include <array>
#include <cassert>
#include <iostream>
using namespace ben10::atrac_detail;
int main(){
    std::array<uint8_t,8> guest{0,1,2,3,4,5,6,7};
    StreamWindow w{20,8,0,8,0};
    assert(w.available()==8&&w.space()==0&&w.remaining_frames(2)==4);
    assert(w.consume(6)&&!w.consume(3));
    assert(w.compact(guest.data())&&guest[0]==6&&guest[1]==7&&w.space()==6);
    assert(!w.append(7)&&w.append(6)&&w.loaded==14&&w.available()==8);
    assert(w.consume(8)&&w.compact(guest.data())&&w.space()==6);
    assert(w.append(6)&&w.remaining_frames(2)==-2);
    assert(w.remaining_frames(2,true,0)==-3);
    assert(w.remaining_frames(2,true,-1)==3); // infinite loop still needs refills
    assert(w.consume(6)&&w.finished(2)&&w.remaining_frames(2)==-2);
    assert(w.seek(4)&&w.base==4&&w.loaded==4&&w.space()==8);
    StreamWindow full{8,8,0,8,0};
    assert(full.remaining_frames(2)==-1&&full.consume(4)&&full.seek(0));
    assert(full.consume(8)&&full.finished(2)&&full.remaining_frames(2)==-1);
    assert(full.remaining_frames(2,true,-1)==-1);
    // Last frame of a full file: finish=true, remains=-1, not zero.
    StreamWindow last{376,376,0,376,0};
    assert(last.consume(376)&&last.finished(376)&&last.remaining_frames(376)==-1);
    // Exact streaming EOF before all pending frames have been consumed.
    StreamWindow streaming{100,40,60,100,80};
    assert(streaming.remaining_frames(4)==-2 && streaming.remaining_frames(4,true,0)==-3);
    assert(streaming.remaining_frames(4,true,1)==5);
    std::array<uint8_t,24> riff{};
    std::memcpy(riff.data(),"RIFF",4);std::memcpy(riff.data()+8,"WAVEdata",8);
    riff[16]=40;
    DataChunk d;
    assert(riff_data_chunk(riff.data(),riff.size(),d)&&d.offset==20&&d.declared==40&&d.present==4);
    riff[12]='J';assert(!riff_data_chunk(riff.data(),riff.size(),d));
    assert(!riff_data_chunk(riff.data(),11,d));
    std::array<uint8_t,32> au{};
    au[0]=0x0f;au[1]=0xd0;au[3]=2;
    assert(psmf_atrac_payload(au.data(),au.size())==24);
    assert(!psmf_atrac_payload(au.data(),au.size()-1));
    au[0]=0;assert(!psmf_atrac_payload(au.data(),au.size()));
    std::cout<<"ATRAC buffer regression tests passed\n";
}
