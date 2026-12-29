"""Conservative builder CFG completion: fill only closed, proved stack-function
gaps in an executable section, not literal pools or zero padding."""
import pathlib,sys
p=pathlib.Path(sys.argv[1]);s=p.read_text()
anchor='    return program;\n}\n\n} // namespace psprecomp'
assert s.count(anchor)==1
patch=r'''
#ifdef PSPRECOMP_V1016_CLOSED_GAPS
    // Account for delay slots, which are emitted inline and deliberately
    // excluded from FunctionAnalysis::labels. Only a gap entirely covered by
    // a conventional, non-indirect, stack-balanced function is admissible.
    std::set<std::uint32_t> covered = program.covered_labels;
    for (const auto pc : program.covered_labels)
        if (decode_allegrex(memory.load32(pc)).has_delay_slot() &&
            is_executable_address(program.executable_ranges, pc+4u))
            covered.insert(pc+4u);
    std::set<std::uint32_t> imports;
    if (const auto module=elf.find_module_info(memory,load_base))
        for (const auto &i:elf.scan_imports(memory,*module)) imports.insert(i.stub_address);
    for (const auto &range : program.executable_ranges) {
        auto pc=range.start;
        while (pc+4u<=range.end) {
            if (covered.contains(pc)) {pc+=4u;continue;}
            const auto begin=pc;
            while (pc+4u<=range.end&&!covered.contains(pc)) pc+=4u;
            const auto end=pc;
            if (begin==range.start || end>=range.end) continue;
            // A lone direct J with NOP delay, enclosed by zero alignment
            // padding and targeting a pre-existing real function seed, is
            // an isolated tail thunk, not a pool of arbitrary data.
            if(end-begin>=8u&&end-begin<=32u){
                std::uint32_t thunk=0;unsigned nonzero=0;
                for(auto a=begin;a<end;a+=4u)if(memory.load32(a)){thunk=a;++nonzero;}
                if(nonzero==1&&thunk+8u<=end&&memory.load32(thunk+4u)==0u){
                    const auto d=decode_allegrex(memory.load32(thunk));
                    if(d.kind==OpcodeKind::J&&program.seeds.contains(direct_jump_target(thunk,d))){
                        auto fn=analyze_function(thunk,memory,program.executable_ranges,program.seeds,max_instructions_per_function);
                        if(fn.labels.size()==1&&fn.labels.contains(thunk)&&fn.unsupported_instruction_count==0&&!fn.truncated){
                            program.seeds.emplace(thunk,"closed_aligned_tail_thunk");
                            program.covered_labels.insert(thunk);program.covered_entry_labels.insert(thunk);
                            label_owners.emplace(thunk,program.functions.size());
                            covered.insert(thunk);covered.insert(thunk+4u);
                            program.functions.push_back(std::move(fn));
                            continue;
                        }
                    }
                }
            }
            if (end-begin<32u || end-begin>512u) continue;
            const auto first=decode_allegrex(memory.load32(begin));
            const auto last=decode_allegrex(memory.load32(end-4u));
            const auto ret=decode_allegrex(memory.load32(end-8u));
            if (first.kind!=OpcodeKind::Addiu||first.rs!=29u||first.rt!=29u||
                first.immediate>=0||(-first.immediate)%8u||
                ret.kind!=OpcodeKind::Jr||ret.rs!=31u||
                last.kind!=OpcodeKind::Addiu||last.rs!=29u||last.rt!=29u||
                last.immediate!=-first.immediate) continue;
            bool valid=true;std::optional<std::int16_t> ra_save;bool ra_restored=false;
            for (auto a=begin;a<end;a+=4u) {
                const auto d=decode_allegrex(memory.load32(a));
                if (d.kind==OpcodeKind::Unsupported||d.kind==OpcodeKind::Vfpu||
                    d.kind==OpcodeKind::Jalr||(d.kind==OpcodeKind::Jr&&a!=end-8u)) {valid=false;break;}
                if (d.kind==OpcodeKind::Sw&&d.rs==29u&&d.rt==31u&&a<begin+64u&&d.immediate>=0&&d.immediate<-first.immediate)
                    ra_save=d.immediate;
                if (d.kind==OpcodeKind::Lw&&d.rs==29u&&d.rt==31u&&a>=end-32u&&ra_save&&d.immediate==*ra_save)
                    ra_restored=true;
                if (d.has_delay_slot()&&(a+4u>=end||decode_allegrex(memory.load32(a+4u)).is_control_flow())) {valid=false;break;}
                if (is_conditional_branch(d.kind)) {const auto target=branch_target(a,d);
                    if(target<begin||target>=end){valid=false;break;}}
                if(d.kind==OpcodeKind::J||d.kind==OpcodeKind::Jal) {
                    const auto target=direct_jump_target(a,d);
                    if((target<begin||target>=end)&&(d.kind==OpcodeKind::J||(!program.seeds.contains(target)&&!imports.contains(target)))) {valid=false;break;}
                }
            }
            if(!valid||!ra_save||!ra_restored) continue;
            auto fn=analyze_function(begin,memory,program.executable_ranges,program.seeds,max_instructions_per_function);
            if(fn.truncated||fn.unsupported_instruction_count||!fn.indirect_call_sites.empty())continue;
            std::set<std::uint32_t> all=fn.labels;
            for(auto a:fn.labels)if(decode_allegrex(memory.load32(a)).has_delay_slot())all.insert(a+4u);
            if(all.size()!=(end-begin)/4u||all.empty()||*all.begin()!=begin||*all.rbegin()!=end-4u)continue;
            // Exact contiguous closure plus matching ABI stack/RA evidence.
            program.seeds.emplace(begin,"closed_stack_function_gap");
            for(auto a:fn.labels)program.covered_labels.insert(a);
            for(auto a:fn.entry_labels){
                const auto [it,inserted]=label_owners.emplace(a,program.functions.size());
                if(!inserted&&it->second!=program.functions.size())++program.overlapping_label_count;
                program.covered_entry_labels.insert(a);
            }
            covered.insert(all.begin(),all.end());
            program.functions.push_back(std::move(fn));
        }
    }
#endif
'''
if "#ifdef PSPRECOMP_V1016_CLOSED_GAPS" in s:
    assert patch+anchor in s,"Existing gap seed patch differs"
else:
    p.write_text(s.replace(anchor,patch+anchor,1))
