from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
a='const bool prepared = native_textures_.read(native_key, entry.tex.data, bytes);'
assert s.count(a)==1
s=s.replace(a,'''const auto v606_mode=ben10::v606::store.mode();
                const bool v606_exact=ben10::v606::store.read(memory,regs,info,native_key,entry.tex.data,bytes);
                const bool prepared = v606_exact || (v606_mode!=ben10::v606::Mode::Audit && native_textures_.read(native_key, entry.tex.data, bytes));''')
# Audit must compare the exact native pixels only after the existing original decoder/tiler completes.
a='''                        }
                    }
                }
                C3D_TexFlush(&entry.tex);'''
assert s.count(a)==1
s=s.replace(a,'''                        }
                    }
                    ben10::v606::store.audit(memory,regs,info,native_key,entry.tex.data,bytes);
                }
                C3D_TexFlush(&entry.tex);''')
p.write_text('#include "psp_exact_texture_bank_v606.hpp"\n'+s)
