"""Add opt-in native source-script profile to actual V1021.1 portable C#
frontend. Clone the verified V828 resolution/HUD/audio profile, NOT the
V1016 supplementary code discovery that changes original generated IDs.
Default and installed-CIA correction remain unchanged. Recipe metadata
is provided privately in a portable package; never embedded in source.
"""
from pathlib import Path
import argparse,re
p=argparse.ArgumentParser();p.add_argument('root',type=Path);p.add_argument('--variant',type=int,choices=(1202,1216,1218),default=1216);a=p.parse_args()
path=a.root/'tools/windows-builder/Program.cs';s=path.read_text(encoding='utf-8-sig')
def one(s,x,y):
 assert s.count(x)==1,(x[:90],s.count(x));return s.replace(x,y,1)
m=re.search(r'(?m)^\s*profile.Items.Insert\(profile.Items.Count-1,new Profile\("V828[^\n]+\);$',s)
assert m;old=m[0];assert '--packed-audio' in old and '--touch-hud' in old and '--native-resolution' in old and '--new3ds-cia' in old
label=f'V{a.variant} — scripts originais nativos / HUD (experimental)'
new=old.replace('V828 — HUD e áudio ARM11 otimizado / resolução nativa',label).replace('psp-aot-v828',f'psp-aot-v{a.variant}').replace('"--packed-audio"));',f'"--packed-audio","--offline-native-packaged","--offline-native-variant","{a.variant}","--enable-native-script"));')
assert '--offline-native-packaged' in new and new!=old
# Keep the first packed-audio profile (V828) as default. Insert after the
# existing V1016 opt-in profile, before the final fallback.
n=re.search(r'(?m)^\s*profile.Items.Insert\(profile.Items.Count-1,new Profile\("V1016[^\n]+\);$',s)
assert n;s=one(s,n[0],n[0]+'\n'+new)
anchor='            if(args.Length==1 && args[0]=="--check-v828-ui") {'
s=one(s,anchor,'''            if(args.Length==1 && args[0]=="--check-native-script-ui") {
                using(var form=new BuilderForm()) {return form.CheckNativeScriptUi()?0:2;}
            }
'''+anchor)
anchor='        internal bool CheckV828Ui() {'
s=one(s,anchor,'''        internal bool CheckNativeScriptUi() {
            if(!CheckV828Ui() || Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--offline-native-packaged")>=0)return false;
            for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--offline-native-packaged")>=0) {
                profile.SelectedIndex=i;
                return CheckV828Ui() && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--native-resolution")>=0 &&
                    Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--touch-hud")>=0 &&
                    Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--new3ds-cia")>=0 &&
                    Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--enable-native-script")>=0;
            }
            return false;
        }
'''+anchor)
# Explain private recipe before starting an experimental build.
anchor='                    args.AddRange(picked.Flags);args.AddRange(new[]{"--build-mode",mode});'
s=one(s,anchor,'''                    if(Array.IndexOf(picked.Flags,"--offline-native-packaged")>=0)
                        Write("Perfil experimental: recompila scripts a partir da ISO original; exige receita privada do pacote, preserva HUD e resolução.");
'''+anchor)
# Preserve BOM and original CRLF for Windows frontend compilation.
path.write_bytes(b'\xef\xbb\xbf'+s.replace('\n','\r\n').encode('utf-8'))
