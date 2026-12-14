"""Check exact patch anchors and compile the actual cache key collision regression."""
import re
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
backend = root / 'third_party/P3P3DS/platform/3ds'
patch = (root / 'cmake/apply_psp_gpu_v31_patch.cmake').read_text()
matches = re.findall(r'v31_replace\((_cpp|_hpp) \[=\[(.*?)\]=\] \[=\[(.*?)\]=\]\)', patch, re.S)
assert len(matches) == 8
source = {v: (backend / ('gpu_renderer.' + ext)).read_text()
          for v, ext in [('_cpp','cpp'),('_hpp','hpp')]}
for v, old, new in matches:
    assert source[v].count(old) == 1, (v, old[:100])
    source[v] = source[v].replace(old, new)
assert source['_cpp'].index('recover_texture_memory();') < source['_cpp'].index('++gpu_stats_.texture_failures;', source['_cpp'].index('recover_texture_memory();'))
key = source['_hpp'].split('    using TextureKey =')[1].split('    std::unordered_map')[0]
with tempfile.TemporaryDirectory() as directory:
    src = Path(directory) / 'texture_key.cpp'
    exe = Path(directory) / 'texture_key'
    src.write_text('#include <array>\n#include <cstdint>\n#include <cstddef>\n#include <unordered_map>\n#include <cassert>\nusing TextureKey =' + key + '''
int main() {
 TextureKey a{0x08800000,3,0,0,512,512,512,0,0};
 TextureKey b{0x08810000,3,0,0,512,512,768,0,0};
 auto old=[](TextureKey k){return (k[0]<<32)^(k[6]<<40);};
 assert(old(a)==old(b)); assert(a!=b);
 std::unordered_map<TextureKey,int,TextureKeyHash> m;
 m[a]=1;m[b]=2;assert(m.size()==2&&m[a]==1&&m[b]==2);
}
''')
    subprocess.run(['g++','-std=c++17','-O2','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(src),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print('V31 pinned GPU patch and texture descriptor collision: PASS')
