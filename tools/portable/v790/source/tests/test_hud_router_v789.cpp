#include "psp_hud_router_v789.hpp"
#include <cassert>
#include <vector>
#include <cstdio>
#include <iostream>
struct V{float x,y,z,w,u,v;bool clipped;};
using namespace psp::v789;
int main(){
 const char*p="v789-router-test-temporary.txt";
 auto*f=std::fopen(p,"w");assert(f);std::fputs("BEN10_HUD_V789\n1234 800000 6 2 64 64 3 0 0 100 0 80 0 64 0 64 1.5 1.5 90 10\n",f);std::fclose(f);
 Router r;assert(r.load(p)&&r.count()==1);
 Key k{0x1234,0x800000,6,2,64,64,3};std::vector<V>v{{4,5,10,1,0,0,false},{70,50,10,1,63,63,false}};
 Bounds b{};assert(Router::bounds(v,2,b));auto*rule=r.match(k,b);assert(rule&&rule->role==0);
 assert(!r.match({0x1235,k.vtype,k.prim,k.count,k.width,k.height,k.format},b));
 auto invalid=v;invalid[1].x=300;assert(Router::bounds(invalid,2,b)&&!r.match(k,b));
 assert(Router::move(v,2,*rule));assert(v[0].x==96&&v[0].y==17.5f&&v[0].z==.5f);
 assert(v[1].x==195&&v[1].u==63&&v[1].v==63);
 // Overlapping rules fail open: no routing guessed.
 f=std::fopen(p,"a");std::fputs("1234 800000 6 2 64 64 3 1 0 100 0 80 0 64 0 64 1 1 0 0\n",f);std::fclose(f);
 assert(r.load(p));std::vector<V>orig{{4,5,10,1,0,0,false},{70,50,10,1,63,63,false}};
 assert(Router::bounds(orig,2,b)&&!r.match(k,b));std::remove(p);
 std::cout<<"PASS: exact texture identity, native hitbounds, position-only routing and fail-open ambiguity\n";
}
