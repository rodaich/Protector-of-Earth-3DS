"""Trace existing cached texture content identity and draw provenance.
Diagnostic only; do not export texture bytes or change rendering."""
from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
anchor='        if (tex != nullptr) {\n            // Decoded contents: texels with alpha > 0 and with a non-black colour.'
insert='''        // Original HUD identification: reuse existing exact cached hash.
        const auto hud788_hash=(tex && last_texture_ && &last_texture_->tex==tex)?last_texture_->hash:0ull;
        std::fprintf(trace_,"  hud788 hash=%016llx through=%u vertex=%08lX index=%08lX\\n",
            static_cast<unsigned long long>(hud788_hash),layout.through?1u:0u,
            static_cast<unsigned long>(vertex_address),static_cast<unsigned long>(index_address));
'''
if 'hud788 hash=' not in s:
 assert s.count(anchor)==1
 s=s.replace(anchor,insert+anchor,1);p.write_text(s)
assert s.count(insert)==1
