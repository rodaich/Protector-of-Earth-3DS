#pragma once
// Adapted from Citro3D v1.7.1 drawArrays.c/drawElements.c, preserving every
// command and order, and using CitroGX's upstream direct Words writer.
// Both original license notices are in vendor/.
#include "vendor/words.hpp"
#include <cstdint>
namespace cgx02 {
using namespace citrogx;
constexpr unsigned arrays_words=22;
constexpr unsigned elements_words(u32 primitive){return primitive==0?30:22;}
inline bool arrays(Words& w,u32 primitive,u32 first,u32 count){
 if(!w.room(arrays_words))return false;
 w.one(reg::PrimitiveConfig,primitive,2);
 w.one(reg::PrimitiveRestart,1);
 w.one(reg::IndexBuffer,0x80000000u);
 w.one(reg::VertexCount,count);w.one(reg::FirstVertex,first);
 w.one(reg::GeometryConfig2,1,1);w.one(reg::StartDraw,0,1);
 w.one(reg::DrawArrays,1);w.one(reg::StartDraw,1,1);
 w.one(reg::GeometryConfig2,0,1);w.one(reg::VertexFunction,1);
 return true;
}
inline bool elements(Words& w,u32 primitive,u32 count,u32 index){
 if(!w.room(elements_words(primitive)))return false;
 bool tri=primitive==0;
 w.one(reg::PrimitiveConfig,tri?0x300u:primitive,2);
 w.one(reg::PrimitiveRestart,1);w.one(reg::IndexBuffer,index);
 w.one(reg::VertexCount,count);w.one(reg::FirstVertex,0);
 if(tri){w.one(reg::GeometryConfig,0x100,2);w.one(reg::GeometryConfig2,0x100,2);}
 w.one(reg::StartDraw,0,1);w.one(reg::DrawElements,1);w.one(reg::StartDraw,1,1);
 if(tri){w.one(reg::GeometryConfig,0,2);w.one(reg::GeometryConfig2,0,2);}
 w.one(reg::VertexFunction,1);w.one(reg::PrimitiveConfig,0,8);w.one(reg::PrimitiveConfig,0,8);
 return true;
}
}
