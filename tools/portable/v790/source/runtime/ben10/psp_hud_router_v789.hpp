#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace psp::v789 {
// Only exact content-identified original PSP draw packets are rerouted.
// Rules are produced from owner-local actual HUD traces; unknown packets
// remain original. No guest values or game state are manufactured.
struct Bounds {float x0,x1,y0,y1,u0,u1,v0,v1;};
struct Key{
 std::uint64_t hash;
 std::uint32_t vtype,prim,count,width,height,format;
};
struct Rule{
 Key key{};std::uint32_t role{};Bounds allowed{};
 float sx{},sy{},tx{},ty{};
 bool match(Key k,const Bounds&b)const noexcept{
  constexpr float eps=0.51f;
  return k.hash==key.hash&&k.vtype==key.vtype&&k.prim==key.prim&&
    k.count==key.count&&k.width==key.width&&k.height==key.height&&k.format==key.format&&
    b.x0>=allowed.x0-eps&&b.x1<=allowed.x1+eps&&b.y0>=allowed.y0-eps&&b.y1<=allowed.y1+eps&&
    b.u0>=allowed.u0-eps&&b.u1<=allowed.u1+eps&&b.v0>=allowed.v0-eps&&b.v1<=allowed.v1+eps;
 }
};
inline std::atomic_bool visible{false};
inline std::atomic_bool enabled{false};
class Router{
 std::array<Rule,128> rules_{};std::size_t count_=0;
 static bool finite(const Rule&r)noexcept{
  for(float f:{r.allowed.x0,r.allowed.x1,r.allowed.y0,r.allowed.y1,r.allowed.u0,r.allowed.u1,r.allowed.v0,r.allowed.v1,r.sx,r.sy,r.tx,r.ty})if(!std::isfinite(f))return false;
  return r.key.hash&&r.key.count>0&&r.key.count<=64&&r.key.width>0&&r.key.width<=512&&r.key.height>0&&r.key.height<=512&&r.key.format<=10&&r.role<8&&
    r.allowed.x0<=r.allowed.x1&&r.allowed.y0<=r.allowed.y1&&r.allowed.u0<=r.allowed.u1&&r.allowed.v0<=r.allowed.v1&&r.sx>0&&r.sy>0&&r.sx<=8&&r.sy<=8;
 }
public:
 bool load(const char*path)noexcept{
  count_=0;auto*f=std::fopen(path,"r");if(!f)return false;
  char row[512];bool version=false;bool ok=true;
  while(std::fgets(row,sizeof row,f)){
   if(row[0]=='#'||row[0]=='\n'||row[0]=='\r')continue;
   if(!version){version=std::strcmp(row,"BEN10_HUD_V789\n")==0||std::strcmp(row,"BEN10_HUD_V789\r\n")==0;if(!version){ok=false;break;}continue;}
   if(count_>=rules_.size()){ok=false;break;}
   Rule r{};unsigned long long hash=0;unsigned vt=0,prim=0,count=0,width=0,height=0,format=0,role=0;int end=0;
   if(std::sscanf(row,"%llx %x %u %u %u %u %u %u %f %f %f %f %f %f %f %f %f %f %f %f %n",
     &hash,&vt,&prim,&count,&width,&height,&format,&role,&r.allowed.x0,&r.allowed.x1,&r.allowed.y0,&r.allowed.y1,&r.allowed.u0,&r.allowed.u1,&r.allowed.v0,&r.allowed.v1,&r.sx,&r.sy,&r.tx,&r.ty,&end)!=20||end<=0){ok=false;break;}
   r.key={hash,vt,prim,count,width,height,format};r.role=role;
   if(!finite(r)){ok=false;break;}
   // If overlapping rules are encountered, runtime returns no match rather
   // than guessing which original semantic element should be moved.
   rules_[count_++]=r;
  }
  std::fclose(f);
  if(!ok||!version||!count_){count_=0;return false;}
  return true;
 }
 std::size_t count()const noexcept{return count_;}
 const Rule* match(Key k,const Bounds&b)const noexcept{
  const Rule*hit=nullptr;
  if(!k.hash)return nullptr;
  for(std::size_t i=0;i<count_;++i)if(rules_[i].match(k,b)){
   if(hit)return nullptr;
   hit=&rules_[i];
  }
  return hit;
 }
 template<class Container> static bool bounds(const Container&v,unsigned count,Bounds&b)noexcept{
  if(count==0||v.size()<count)return false;
  b={v[0].x,v[0].x,v[0].y,v[0].y,v[0].u,v[0].u,v[0].v,v[0].v};
  for(unsigned i=0;i<count;++i){
   const auto&s=v[i];
   if(s.clipped||!std::isfinite(s.x)||!std::isfinite(s.y)||!std::isfinite(s.u)||!std::isfinite(s.v)||!std::isfinite(s.w)||s.w==0)return false;
   if(s.x<b.x0)b.x0=s.x;if(s.x>b.x1)b.x1=s.x;
   if(s.y<b.y0)b.y0=s.y;if(s.y>b.y1)b.y1=s.y;
   if(s.u<b.u0)b.u0=s.u;if(s.u>b.u1)b.u1=s.u;
   if(s.v<b.v0)b.v0=s.v;if(s.v>b.v1)b.v1=s.v;
  }
  return true;
 }
 template<class Container> static bool move(Container&v,unsigned count,const Rule&r)noexcept{
  // Validate transformed vertices first; no partial modification on mismatch.
  for(unsigned i=0;i<count;++i){
   const float x=v[i].x*r.sx+r.tx,y=v[i].y*r.sy+r.ty;
   if(!std::isfinite(x)||!std::isfinite(y)||x<-.51f||x>320.51f||y<-.51f||y>240.51f)return false;
  }
  for(unsigned i=0;i<count;++i){v[i].x=v[i].x*r.sx+r.tx;v[i].y=v[i].y*r.sy+r.ty;v[i].z=.5f;}
  return true;
 }
};
}
