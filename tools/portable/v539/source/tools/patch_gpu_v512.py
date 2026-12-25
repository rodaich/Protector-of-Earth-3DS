from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:100],v.count(a));return v.replace(a,b,1)
def cpp(a,b):
 global s;s=one(s,a,b)
def hpp(a,b):
 global t;t=one(t,a,b)
hpp('    unsigned raw_mode495_{};','    bool raw_expand_requested512_{},raw_expand_active512_{};\n    unsigned raw_mode495_{};')
hpp('    unsigned raw_vertex_mode495()const{return raw_mode495_;}','''    unsigned raw_vertex_mode495()const{return raw_mode495_;}
    bool raw_expand_requested512()const{return raw_expand_requested512_;}
    bool raw_expand_active512()const{return raw_expand_active512_;}
    bool raw_resident_bank512()const{return resident_geometry_!=nullptr||large_geometry_!=nullptr;}''')
cpp('    transient_vertex_bytes_ = vertex_bytes_;\n    if (vertex_bytes_ == psp::v35::expanded_bytes) {','''    transient_vertex_bytes_ = vertex_bytes_;
    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v512-expanded-raw.flag","rb")){
        raw_expand_requested512_=std::fgetc(f)=='P';std::fclose(f);
    }
    // Original V502 ALL used every model draw through raw and found zero
    // canonical resident hits, yet reserved 1.1 MiB of the vertex arena.
    // Only allow this explicit candidate with all-raw, nonresident mode.
    // Exact canonical fallback remains available; V500 bounds 16-bit indices.
    raw_expand_active512_=raw_expand_requested512_&&raw_mode495_==2u&&
        !raw_resident497_&&raw_policy504_==psp::v504::Mode::All&&vertex_bytes_==psp::v35::expanded_bytes;
    if (vertex_bytes_ == psp::v35::expanded_bytes && !raw_expand_active512_) {''')
c.write_text(s);h.write_text(t);print('V512 reuse otherwise unused original linear arena for all-raw transient blocks')
