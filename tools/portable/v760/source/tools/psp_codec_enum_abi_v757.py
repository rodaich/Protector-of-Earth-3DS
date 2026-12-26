"""Prepare private FFmpeg include overlay, preserving 32-bit library enum ABI
while keeping project's C++ enum ABI identical in all translation units.
Reject unless ARM objects attest exact size/alignment/offsets for every field
used by the decoder. No library binary or SDK is modified.
"""
import argparse, pathlib,re,shutil,subprocess,hashlib,json,struct
p=argparse.ArgumentParser();p.add_argument('include',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);p.add_argument('cxx',type=pathlib.Path);p.add_argument('objcopy',type=pathlib.Path);a=p.parse_args();src=a.include.resolve();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
pattern=re.compile(r'(?m)^([ \t]*(?:typedef[ \t]+)?enum)([ \t]+[A-Za-z_]\w*)?([ \t\r\n]*\{)');changed=[];count=0
for f in src.rglob('*.h'):
 rel=f.relative_to(src);q=out/rel;q.parent.mkdir(parents=True,exist_ok=True)
 s=f.read_text(encoding="utf-8");x,n=pattern.subn(lambda m:m[1]+' __attribute__((mode(SI)))'+(m[2]or'')+m[3],s)
 if n:changed.append({'header':str(rel),'definitions':n});count+=n
 if not q.exists()or q.read_text(encoding="utf-8")!=x:q.write_text(x,encoding="utf-8")
assert count>=40 and any(x['header']=='libavutil/pixfmt.h'for x in changed)
# Same flags as actual C++ AV users; the short enum flag is the only distinction.
# Include all AV fields touched by psp_avc_decoder/psp_atrac_hle and related ABI types.
fields={'AVCodecContext':'codec_type codec_id bit_rate extradata extradata_size thread_count sample_rate block_align ch_layout max_pixels pix_fmt sample_fmt color_range request_sample_fmt','AVFrame':'data linesize extended_data width height nb_samples format pict_type color_range color_primaries color_trc colorspace chroma_location ch_layout pts','AVPacket':'buf pts dts data size flags stream_index','AVChannelLayout':'order nb_channels u opaque','AVCodec':'name type id capabilities','AVFrameSideData':'type data size metadata buf'}
enums='AVMediaType AVCodecID AVPixelFormat AVSampleFormat AVChannelOrder AVChannel AVColorRange AVColorPrimaries AVColorTransferCharacteristic AVColorSpace AVChromaLocation AVPictureType AVFrameSideDataType AVDiscard AVAudioServiceType AVFieldOrder'.split()
vals=[]
for n,fs in fields.items():
 vals.extend([f'sizeof({n})',f'alignof({n})'])
 for fld in fs.split():vals.extend([f'offsetof({n},{fld})',f'sizeof((({n}*)0)->{fld})'])
for n in enums:vals.extend([f'sizeof(enum {n})',f'alignof(enum {n})',f'unsigned(std::is_signed_v<std::underlying_type_t<enum {n}>>)'])
code='''#include <cstdint>\n#include <cstddef>\n#include <type_traits>\nextern "C" {\n#include <libavcodec/avcodec.h>\n#include <libavutil/channel_layout.h>\n#include <libavutil/frame.h>\n}\nextern "C" __attribute__((used,section(".v757abi"))) const uint32_t report[] = {'''+','.join(vals)+'''};\n'''
probe=out/'v757_abi_probe.cpp';probe.write_text(code);blobs=[]
for tag,inc,flag in [('baseline',src,'-fno-short-enums'),('overlay',out,'-fshort-enums')]:
 obj=out/(tag+'.o');raw=out/(tag+'.bin');subprocess.run([a.cxx,'-std=gnu++20','-march=armv6k','-mtune=mpcore','-mfloat-abi=hard','-mtp=soft',flag,'-I'+str(inc),'-c',probe,'-o',obj],check=True);subprocess.run([a.objcopy,'-O','binary','--only-section=.v757abi',obj,raw],check=True);blobs.append(raw.read_bytes())
assert len(blobs[0])==4*len(vals)==len(blobs[1]);aa,bb=[struct.unpack('<'+'I'*len(vals),b)for b in blobs];diff=[{'field':n,'baseline':x,'overlay':y}for n,x,y in zip(vals,aa,bb)if x!=y];assert not diff,diff
report={'exact_ARM11_abi_fields':len(vals),'enum_definitions_patched':count,'changed_headers':len(changed),'abi_sha256':hashlib.sha256(blobs[0]).hexdigest(),'fields':[{ 'expression':n,'value':x}for n,x in zip(vals,aa)],'matches':True,'diagnostic_only':True}
(out/'abi-proof.json').write_text(json.dumps(report,indent=2));print(json.dumps({k:v for k,v in report.items()if k!='fields'}))
