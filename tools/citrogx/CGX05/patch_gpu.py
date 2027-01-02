#!/usr/bin/env python3
from pathlib import Path
import sys

def patch(source,pairs):
    for old,new in pairs:
        if source.count(old)!=1:raise SystemExit('CGX05 incompatible renderer anchor: '+old[:90])
        source=source.replace(old,new,1)
    return source

def apply(cpp,hdr):
    s=patch(cpp.read_text(),[
        ('GpuRenderer::GpuRenderer() {','''GpuRenderer::GpuRenderer() {
    if(auto* f=std::fopen("sdmc:/3ds/psp-iso/cgx05-frame-budget.flag","rb")) {std::fclose(f);cgx05_enabled_=true;}'''),
        ('    C3D_FrameBegin(0); // waits until the GPU finished the previous frame','''    if(cgx05_enabled_){
        const auto start05=svcGetSystemTick();
        const bool ok05=C3D_FrameBegin(0);
        const auto waited05=svcGetSystemTick()-start05;
        // Read only after the library fenced the preceding queue. The very first
        // accepted begin has no prior sample. Never add a profiling GPU wait.
        const double gpu05=ok05&&cgx05_budget_.pending?C3D_GetDrawingTime():0.0;
        cgx05_budget_.begin(ok05,waited05/CPU_TICKS_PER_MSEC,gpu05);
    }else C3D_FrameBegin(0); // original render path'''),
        ('    C3D_FrameEnd(GX_CMDLIST_FLUSH);','''    C3D_FrameEnd(GX_CMDLIST_FLUSH);
    if(cgx05_enabled_)cgx05_budget_.end(C3D_GetProcessingTime());''')])
    h=patch(hdr.read_text(),[
        ('#pragma once','#pragma once\n#include "cgx05/cgx_budget.hpp"'),
        ('    [[nodiscard]] const GpuStats &gpu_stats() const { return gpu_stats_; }','''    [[nodiscard]] const GpuStats &gpu_stats() const { return gpu_stats_; }
    bool cgx05_enabled()const noexcept{return cgx05_enabled_;}
    std::string cgx05_report()const{return cgx05_budget_.report();}'''),
        ('    bool quiet329_{};','    bool quiet329_{};\n    bool cgx05_enabled_{};cgx05::Budget cgx05_budget_;')])
    cpp.write_text(s);hdr.write_text(h)
if __name__=='__main__':apply(*map(Path,sys.argv[1:3]))
