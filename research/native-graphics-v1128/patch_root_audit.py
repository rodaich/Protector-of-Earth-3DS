"""Keep original root audit alive when a native helper returns to the original local dispatcher; record exact continuation points. Does not change original execution path."""
from pathlib import Path
import sys
s,h=map(Path,sys.argv[1:3]);t=s.read_text();a='''        audit1121.abort();
        if(result1121==psp::v1121::Dispatch){local_pc=jump_target;entry_id=0u;goto LOCAL_DISPATCH;}
        return;''';b='''        if(result1121==psp::v1121::Dispatch){audit1121.continuation(jump_target);local_pc=jump_target;entry_id=0u;goto LOCAL_DISPATCH;}
        audit1121.exit(ctx.pc);audit1121.abort();
        return;''';assert t.count(a)==1;t=t.replace(a,b,1);s.write_text(t)
t=h.read_text();a='inline Stats stats{};';b='''inline Stats stats{};
struct Target { U pc{}; Q count{}; };
inline Target dispatch_targets[128]{},exit_targets[128]{};
inline Q dispatch_total{},exit_total{},target_overflow{};
inline void target(Target*ts,U pc)noexcept{for(unsigned i=0;i<128;++i){if(ts[i].count==0u||ts[i].pc==pc){ts[i].pc=pc;++ts[i].count;return;}}++target_overflow;}
''';assert t.count(a)==1;t=t.replace(a,b)
a=' void abort()noexcept';b=''' void continuation(U pc)noexcept{if(pending_){++dispatch_total;target(dispatch_targets,pc);}}
 void exit(U pc)noexcept{if(pending_){++exit_total;target(exit_targets,pc);}}
 void abort()noexcept''';assert t.count(a)==1;t=t.replace(a,b,1)
a='}\n}\n';assert t.endswith(a);t=t[:-len(a)]+'''if(f){std::fprintf(f,"V1124 dispatch=%llu exit=%llu overflow=%llu\\n",(unsigned long long)dispatch_total,(unsigned long long)exit_total,(unsigned long long)target_overflow);for(const auto&x:dispatch_targets)if(x.count)std::fprintf(f,"dispatch_pc=%08x count=%llu\\n",x.pc,(unsigned long long)x.count);for(const auto&x:exit_targets)if(x.count)std::fprintf(f,"exit_pc=%08x count=%llu\\n",x.pc,(unsigned long long)x.count);}}
}
''';h.write_text(t)
