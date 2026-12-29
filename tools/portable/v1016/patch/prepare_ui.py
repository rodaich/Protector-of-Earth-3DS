"""Add opt-in complete-code profile while preserving stable V828 default."""
import pathlib,sys,re
p=pathlib.Path(sys.argv[1])/'tools/windows-builder/Program.cs';s=p.read_text(encoding='utf-8-sig')
def once(x,y):
 global s
 assert s.count(x)==1,(x[:100],s.count(x));s=s.replace(x,y,1)
a='            if(args.Length==1 && args[0]=="--check-v935-ui") {'
once(a,'''            if(args.Length==1 && args[0]=="--check-v1016-ui") {
                using(var form=new BuilderForm()) {return form.CheckV1016Ui()?0:2;}
            }
'''+a)
a='Text="PSP Recomp Builder V935 • Portable offline • New 3DS";'
once(a,a.replace('V935','V1016'))
a='Builder V935 • ISO local → 3DSX / CIA / SD'
once(a,a.replace('V935','V1016'))
m=re.search(r'(?m)^\s*profile.Items.Insert\(profile.Items.Count-1,new Profile\("V935[^\n]+\);$',s)
assert m
old=m[0];new=old.replace('V935 — áudio ARM11 experimental / HUD / resolução nativa','V1016 — código completo / HUD / resolução nativa (experimental)').replace('psp-aot-v935','psp-aot-v1016').replace('"--ordered-audio"));','"--ordered-audio","--v1016-full-code"));')
assert new!=old and '--v1016-full-code' in new
once(old,old+'\n'+new)
a='        internal bool CheckV935Ui() {'
once(a,'''        internal bool CheckV1016Ui() {
            if(!CheckV828Ui() || Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--v1016-full-code")>=0) return false;
            for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--v1016-full-code")>=0) {
                profile.SelectedIndex=i;
                return CheckV828Ui() && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--native-resolution")>=0 && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--touch-hud")>=0;
            }
            return false;
        }
'''+a)
p.write_text(s,encoding='utf-8')
