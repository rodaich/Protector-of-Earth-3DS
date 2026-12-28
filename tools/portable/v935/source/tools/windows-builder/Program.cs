using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace PspRecompBuilder {
    static class Program {
        [STAThread]
        static int Main(string[] args) {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            if(args.Length==1 && args[0]=="--check-v935-ui") {
                using(var form=new BuilderForm()) {return form.CheckV935Ui()?0:2;}
            }
            if(args.Length==1 && args[0]=="--check-v828-ui") {
                using(var form=new BuilderForm()) {return form.CheckV828Ui()?0:2;}
            }
            if(args.Length==1 && args[0]=="--check-v820-ui") {
                using(var form=new BuilderForm()) {return form.CheckV820Ui()?0:2;}
            }
            if(args.Length==1 && args[0]=="--check-v790-ui") {
                using(var form=new BuilderForm()) {return form.CheckV790Ui()?0:2;}
            }
            if(args.Length==1 && args[0]=="--check-v760-ui") {
                using(var form=new BuilderForm()) {return form.CheckV760Ui()?0:2;}
            }
            if(args.Length==1 && args[0]=="--check-v692-ui") {
                using(var form=new BuilderForm()) {return form.CheckV692Ui()?0:2;}
            }
            if(args.Length==1 && args[0]=="--check-v672-ui") {
                using(var form=new BuilderForm()) {return form.CheckV672Ui()?0:2;}
            }
            if(args.Length==1 && args[0]=="--check-v642-ui") {
                using(var form=new BuilderForm()) {return form.CheckV642Ui()?0:2;}
            }
            if(args.Length==1 && args[0]=="--check-v608-ui") {
                try { using(var form=new BuilderForm()) {return form.CheckV608Ui()?0:2;} }
                catch {return 3;}
            }
            if(args.Length==1 && args[0]=="--check-v539-ui") {
                try { using(var form=new BuilderForm()) {return form.CheckV539Ui()?0:2;} }
                catch {return 3;}
            }
            if(args.Length==1 && args[0]=="--check-v523-ui") {
                try { using(var form=new BuilderForm()) {return form.CheckV523Ui()?0:2;} }
                catch {return 3;}
            }
            if(args.Length==1 && args[0]=="--check-v503-ui") {
                try { using(var form=new BuilderForm()) {return form.CheckV503Ui()?0:2;} }
                catch {return 3;}
            }
            if(args.Length==1 && args[0]=="--check-v474-ui") {
                try { using(var form=new BuilderForm()) {return form.CheckV474Ui()?0:2;} }
                catch {return 3;}
            }
            if(args.Length==1 && args[0]=="--check-v465-ui") {
                try { using(var form=new BuilderForm()) {return form.CheckV465Ui()?0:2;} }
                catch {return 1;}
            }
            if(args.Length==1 && args[0]=="--check-output-ui") {
                try { using(var form=new BuilderForm()) {return form.CheckOutputUi()?0:2;} }
                catch {return 1;}
            }
            if(args.Length==3 && args[0]=="--check-subprocess") {
                try { using(var form=new BuilderForm()) { return form.CheckSubprocess(args[1],args[2]) ? 0 : 2; } }
                catch { return 1; }
            }
            Application.Run(new BuilderForm());
            return 0;
        }
    }

    sealed class Profile {
        public readonly string Label, Output;
        public readonly string[] Flags;
        public Profile(string label, string output, params string[] flags) {
            Label=label; Output=output; Flags=flags;
        }
        public override string ToString() { return Label; }
    }

    sealed class BuilderForm : Form {
        const string Repo="https://github.com/rodaich/Protector-of-Earth-3DS.git";
        const string Branch="performance/ge-fast-v44";
        readonly TextBox iso=new TextBox(), source=new TextBox(), dkp=new TextBox(), msys=new TextBox(), log=new TextBox();
        readonly ComboBox profile=new ComboBox(), buildMode=new ComboBox();
        readonly NumericUpDown jobs=new NumericUpDown();
        readonly Button selectIso=new Button(), selectSource=new Button(), selectDkp=new Button(), selectMsys=new Button(), build=new Button(), openOutput=new Button(), cancel=new Button();
        readonly Label status=new Label();
        readonly ProgressBar progress=new ProgressBar();
        readonly ConcurrentQueue<string> events=new ConcurrentQueue<string>();
        readonly Timer timer=new Timer();
        readonly object logLock=new object();
        StreamWriter logWriter;
        string outputFolder;
        bool busy;
        readonly object processLock=new object();
        Process activeProcess;
        volatile bool cancelRequested, packageBusy;
        void StopActive() {
            lock(processLock) {
                if(activeProcess==null || packageBusy || activeProcess.HasExited) return;
                try {
                    using(var killer=Process.Start(new ProcessStartInfo("taskkill.exe","/PID "+activeProcess.Id+" /T /F"){UseShellExecute=false,CreateNoWindow=true})) killer.WaitForExit();
                } catch(Exception ex) {Write("Cancelamento: "+ex.Message);}
            }
        }
        void RequestCancellation() {
            if(!busy || cancelRequested)return;
            if(MessageBox.Show(this,"Cancelar a compilação atual? Os arquivos completos serão preservados.","Cancelar",MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes)return;
            cancelRequested=true;cancel.Enabled=false;status.Text=packageBusy?"Cancelamento após preparação segura...":"Cancelando...";
            Task.Run((Action)StopActive);
        }

        public BuilderForm() {
            Text="PSP Recomp Builder V935 • Portable offline • New 3DS";
            StartPosition=FormStartPosition.CenterScreen;
            ClientSize=new Size(890,660); MinimumSize=new Size(760,620);
            Font=new Font("Segoe UI",10f);
            BackColor=Color.FromArgb(24,27,35); ForeColor=Color.White;
            var table=new TableLayoutPanel { Dock=DockStyle.Fill, Padding=new Padding(20), ColumnCount=3, RowCount=12 };
            table.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,115));
            table.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));
            table.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,130));
            foreach (int size in new[]{62,42,42,42,42,42,42,42,52,30}) table.RowStyles.Add(new RowStyle(SizeType.Absolute,size));
            table.RowStyles.Add(new RowStyle(SizeType.Percent,100));
            table.RowStyles.Add(new RowStyle(SizeType.Absolute,28));
            var title=new Label { Text="PSP RECOMP  /  NEW 3DS\nBuilder V935 • ISO local → 3DSX / CIA / SD", Font=new Font("Segoe UI",15f,FontStyle.Bold), Dock=DockStyle.Fill, TextAlign=ContentAlignment.MiddleLeft, ForeColor=Color.FromArgb(111,230,164) };
            table.Controls.Add(title,0,0); table.SetColumnSpan(title,3);
            AddLabel(table,"ISO original",1);
            iso.Dock=DockStyle.Fill; iso.PlaceholderFallback();
            table.Controls.Add(iso,1,1);
            SetupButton(selectIso,"Selecionar...");
            selectIso.Click+=delegate { using(var d=new OpenFileDialog { Filter="ISO de PSP (*.iso)|*.iso|Todos os arquivos (*.*)|*.*", CheckFileExists=true, Title="Selecione a sua ISO original" }) if(d.ShowDialog(this)==DialogResult.OK) iso.Text=d.FileName; };
            table.Controls.Add(selectIso,2,1);
            AddLabel(table,"Código-fonte",2);
            source.Dock=DockStyle.Fill;
            source.Text=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"PSPRecompBuilder","source-ge-v43");
            string bundledSource=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"source");
            bool bundledNative=File.Exists(Path.Combine(bundledSource,"tools","psp_builder_pair_v196.py")) &&
                File.Exists(Path.Combine(bundledSource,"tools","psp_sd_layout_v200.py")) &&
                File.Exists(Path.Combine(bundledSource,"third_party","P3P3DS","CMakeLists.txt"));
            if(bundledNative)source.Text=bundledSource;
            table.Controls.Add(source,1,2);
            SetupButton(selectSource,"Alterar pasta...");
            selectSource.Click+=delegate { using(var d=new FolderBrowserDialog { Description="Pasta para o código-fonte e as compilações", ShowNewFolderButton=true }) { if(Directory.Exists(source.Text)) d.SelectedPath=source.Text; if(d.ShowDialog(this)==DialogResult.OK) source.Text=d.SelectedPath; } };
            table.Controls.Add(selectSource,2,2);
            AddLabel(table,"devkitPro",3);
            dkp.Dock=DockStyle.Fill;
            var embeddedMsys=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"msys64");
            var embeddedDkp=Path.Combine(embeddedMsys,"opt","devkitpro");
            dkp.Text=DevkitComplete(embeddedDkp)?embeddedDkp:DetectDevkitPro(null);
            table.Controls.Add(dkp,1,3);SetupButton(selectDkp,"Alterar pasta...");
            selectDkp.Click+=delegate { ChooseFolder(dkp,"Pasta devkitPro (contendo devkitARM e libctru)"); };table.Controls.Add(selectDkp,2,3);
            AddLabel(table,"MSYS2",4);
            msys.Dock=DockStyle.Fill;
            msys.Text=File.Exists(Path.Combine(embeddedMsys,"usr","bin","bash.exe"))?embeddedMsys:DetectRoot("MSYS2_ROOT",@"C:\msys64","usr","bin","bash.exe");
            table.Controls.Add(msys,1,4);SetupButton(selectMsys,"Alterar pasta...");
            selectMsys.Click+=delegate { ChooseFolder(msys,"Pasta MSYS2 x64 (contendo usr/bin/bash.exe)"); };table.Controls.Add(selectMsys,2,4);
            AddLabel(table,"Perfil",5);
            profile.DropDownStyle=ComboBoxStyle.DropDownList; profile.Dock=DockStyle.Fill;
            profile.Items.Add(new Profile("New 3DS — PICA200 + cache 4 MiB (recomendado)","psp-aot-pica200-cache","--iso-cache","--iso-cache-mib","4"));
            profile.Items.Add(new Profile("New 3DS — PICA200 + cache 8 MiB + AOT O2 (experimental)","psp-aot-pica200-cache-mib8-o2","--iso-cache","--iso-cache-mib","8","--aot-opt","speed"));
            profile.Items.Add(new Profile("Reference — ARM11 / software","psp-aot-software","--software-ge"));
            profile.Items.Add(new Profile("Worker — PICA200 / núcleo 2 (flag experimental)","psp-aot-pica200-worker","--ge-worker"));
            profile.Items.Add(new Profile("Worker Cache — PICA200 / núcleo 2 (flag experimental)","psp-aot-pica200-worker-cache","--ge-worker","--iso-cache"));
            profile.Items.Add(new Profile("Worker + cache 8 MiB + AOT O2 (experimental)","psp-aot-pica200-worker-cache-mib8-o2","--ge-worker","--iso-cache","--iso-cache-mib","8","--aot-opt","speed"));
            profile.Items.Add(new Profile("V7 — ARM11 raster / Worker + V6 + cache 8 MiB + AOT O2","psp-aot-pica200-worker-cache-mib8-o2-v5-v6-v7","--ge-worker","--iso-cache","--iso-cache-mib","8","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7"));
            profile.Items.Add(new Profile("V7 — ARM11 raster / Síncrono + V6 + cache 8 MiB + AOT O2","psp-aot-pica200-cache-mib8-o2-v5-v6-v7","--iso-cache","--iso-cache-mib","8","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7"));
            profile.Items.Add(new Profile("V6 — Worker + plano offline ISO + cache 8 MiB + AOT O2","psp-aot-pica200-worker-cache-mib8-o2-v5-v6","--ge-worker","--iso-cache","--iso-cache-mib","8","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6"));
            profile.Items.Add(new Profile("V6 — Síncrono + plano offline ISO + cache 8 MiB + AOT O2","psp-aot-pica200-cache-mib8-o2-v5-v6","--iso-cache","--iso-cache-mib","8","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6"));
            profile.Items.Add(new Profile("V5 — GE híbrido (GPU-first etapa 1) / Worker + cache 8 MiB + AOT O2","psp-aot-pica200-worker-cache-mib8-o2-v5","--ge-worker","--iso-cache","--iso-cache-mib","8","--aot-opt","speed","--gpu-first-v5"));
            profile.Items.Add(new Profile("V5 — GE híbrido (GPU-first etapa 1) / síncrono + cache 8 MiB + AOT O2","psp-aot-pica200-cache-mib8-o2-v5","--iso-cache","--iso-cache-mib","8","--aot-opt","speed","--gpu-first-v5"));
            profile.Items.Add(new Profile("PICA200 — controle síncrono","psp-aot-pica200"));
            profile.Items.Add(new Profile("Software Cache — ARM11 / software / cache RAM","psp-aot-software-cache","--software-ge","--iso-cache"));
            for(int revision=8;revision<=29;revision++) {
                profile.Items.Add(new Profile("V"+revision+" — pacote sem ISO / Worker","psp-aot-pica200-worker-cache-mib8-o2-v5-v6-v7-r"+revision,"--ge-worker","--iso-cache","--iso-cache-mib","8","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision",revision.ToString()));
                profile.Items.Add(new Profile("V"+revision+" — pacote sem ISO / Síncrono","psp-aot-pica200-cache-mib8-o2-v5-v6-v7-r"+revision,"--iso-cache","--iso-cache-mib","8","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision",revision.ToString()));
            }
            profile.Items.Add(new Profile("V31 — GPU direta PICA200 / recuperação de texturas","psp-aot-pica200-cache-mib8-o2-v5-v6-v7-r31","--iso-cache","--iso-cache-mib","8","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","31"));
            profile.Items.Add(new Profile("V32 — Texturas nativas PICA200 (cache local opcional)","psp-aot-pica200-cache-mib8-o2-v5-v6-v7-r32","--iso-cache","--iso-cache-mib","8","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","32"));
            profile.Items.Add(new Profile("V33 — Banco residente em RAM + recuperação seletiva PICA200","psp-aot-pica200-cache-o2-v5-v6-v7-r33","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","33"));
            profile.Items.Add(new Profile("V34 — GE otimizada / arena ampliada / AOT","psp-aot-pica200-cache-o2-v5-v6-v7-r34","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","34"));
            profile.Items.Add(new Profile("V35 — Geometria residente GPU / índices diretos / AOT perfilado","psp-aot-pica200-cache-o2-v5-v6-v7-r35","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","35"));
            profile.Items.Add(new Profile("V36 — Texturas residentes / identidade exata / scanout rápido","psp-aot-pica200-cache-o2-v5-v6-v7-r36","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","36"));
            profile.Items.Add(new Profile("V37 — AOT com registros de transferência (controle)","psp-aot-pica200-cache-o2-v5-v6-v7-r37-transfer-debug","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","37","--keep-transfer-records"));
            profile.Items.Add(new Profile("V37 — AOT de produção / sem diagnóstico por desvio","psp-aot-pica200-cache-o2-v5-v6-v7-r37","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","37"));
            profile.Items.Add(new Profile("V38 — Geometria residente média / AOT de produção","psp-aot-pica200-cache-o2-v5-v6-v7-r38","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","38"));
            profile.Items.Add(new Profile("V39 — Pipeline nativo / geometria / materiais / AOT / núcleo 2","psp-aot-pica200-cache-o2-v5-v6-v7-r39","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","39"));
            profile.Items.Add(new Profile("V40 — Controle A/B sem épocas de escrita","psp-aot-pica200-cache-o2-v5-v6-v7-r40-no-epochs","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","40","--v40-no-epochs"));
            profile.Items.Add(new Profile("V40 — CPU / épocas de escrita / GE / AOT","psp-aot-pica200-cache-o2-v5-v6-v7-r40","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","40"));
            profile.Items.Add(new Profile("V41 — Escritas experimentais (leitura const)","psp-aot-pica200-cache-o2-v5-v6-v7-r41-epochs","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","41", "--v41-epochs"));
            profile.Items.Add(new Profile("V41 — Triângulos degenerados (experimental)","psp-aot-pica200-cache-o2-v5-v6-v7-r41-degenerate","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","41", "--v41-drop-degenerate"));
            profile.Items.Add(new Profile("V41 — GE rápido / AOT por tempo","psp-aot-pica200-cache-o2-v5-v6-v7-r41","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","41"));
            profile.Items.Add(new Profile("V42 — Qualidade normal / CLUT reutilizado","psp-aot-pica200-cache-o2-v5-v6-v7-r42","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","42"));
            profile.Items.Add(new Profile("V42 — Desempenho 240×136 + luz simplificada (experimental)","psp-aot-pica200-cache-o2-v5-v6-v7-r42-fast","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","42","--v42-fast"));
            profile.Items.Add(new Profile("V43 — Qualidade exata / cache incremental","psp-aot-r43","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","43"));
            profile.Items.Add(new Profile("V43 — Desempenho agressivo (experimental)","psp-aot-r43-fast","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","43","--v42-fast"));
            profile.Items.Add(new Profile("V44 — Desempenho / conversão direta de vértices","psp-aot-r44-fast","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","44","--v42-fast"));
            profile.Items.Add(new Profile("V44 — Turbo / efeitos reduzidos (experimental)","psp-aot-r44-turbo","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","44","--v42-fast","--v44-effects"));
            profile.Items.Add(new Profile("V69 — Resolução nativa / AOT / multicore (experimental)","psp-aot-r55-native69","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","55","--native-resolution","--v67-async-queue"));
            // Experimental worker remains opt-in; retain the previous default.
            profile.Items.Insert(profile.Items.Count-1,new Profile("V129 — Núcleo dedicado / resolução nativa (experimental)","psp-aot-r55-snapshot129","--iso-cache","--iso-cache-mib","4","--aot-opt","speed","--gpu-first-v5","--offline-plan-v6","--raster-v7","--revision","55","--native-resolution","--v70-vram-account","--v71-texture-compare","--v72-native-pacing","--v75-dma-overlap","--v76-uniform-groups","--v77-ge-matrix","--v78-ge-plain","--v129-snapshot-overlap"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V182 — New3DS nativo + CIA/SD (experimental local)", "psp-aot-v182", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v182","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V190 — New3DS nativo + registradores + CIA/SD (experimental local)", "psp-aot-v190", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V200 — New3DS nativo / áudio otimizado + CIA/SD (experimental local)", "psp-aot-v200", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V313 — New3DS nativo / menos engasgos (GE sem coleta por desenho)", "psp-aot-v313", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v313-native","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V365 — New3DS nativo / cópia ARM11 otimizada / CIA e SD (recomendado)", "psp-aot-v365", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v365-native","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V451 — New3DS nativo / quarto núcleo opcional / CIA e SD", "psp-aot-v451", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v451-native","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V465 — New3DS nativo / AOT O3 + GCSE / CIA e SD", "psp-aot-v465", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v465-native","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V474 — New3DS nativo / memória WAD + áudio compacto / CIA e SD", "psp-aot-v474", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v474-native","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V503 — New3DS nativo / GPU direta + cache / áudio e memória (experimental)", "psp-aot-v503", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v503-native","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V523 — New3DS nativo / menos sincronizações GPU (experimental)", "psp-aot-v523", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v523-native","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V581 — New3DS nativo / áudio pré-convertido (experimental)", "psp-aot-v539", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V608 — áudio ampliado 256 MiB + texturas nativas (experimental)", "psp-aot-v539", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","256","--exact-textures"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V599 — áudio ampliado (128 MiB) / experimental", "psp-aot-v539", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","128"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V599 — áudio ampliado (256 MiB) / experimental", "psp-aot-v539", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","256"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V599 — áudio ampliado (até 2 GiB) / experimental", "psp-aot-v539", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","2048"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V642 — áudio ampliado compacto sem perdas / experimental", "psp-aot-v539", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","2048","--compact-audio"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V672 — áudio compacto + cutscenes nativas otimizadas / experimental", "psp-aot-v672", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","2048","--compact-audio","--native-avc-fast"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V692 — cache de áudio antecipado + resolução nativa / experimental", "psp-aot-v692", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","2048","--compact-audio","--native-avc-fast","--cache-prefetch"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V760 — ABI consistente + cache de áudio / resolução nativa", "psp-aot-v760", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","2048","--compact-audio","--native-avc-fast","--cache-prefetch","--stable-abi"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V790 — Omnitrix e HUD tátil / resolução nativa", "psp-aot-v790", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","2048","--compact-audio","--native-avc-fast","--cache-prefetch","--stable-abi","--touch-hud"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V820 — HUD tátil e áudio adaptativo / resolução nativa", "psp-aot-v820", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","2048","--compact-audio","--native-avc-fast","--cache-prefetch","--stable-abi","--touch-hud","--audio-cadence"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V828 — HUD e áudio ARM11 otimizado / resolução nativa", "psp-aot-v828", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","2048","--compact-audio","--native-avc-fast","--cache-prefetch","--stable-abi","--touch-hud","--audio-cadence","--packed-audio"));
            profile.Items.Insert(profile.Items.Count-1,new Profile("V935 — áudio ARM11 experimental / HUD / resolução nativa", "psp-aot-v935", "--revision","55","--native-resolution","--v129-snapshot-overlap","--v196-native-profile","v190","--v198-pcm-bulk","--v539-native","--new3ds-cia","--sd-layout","--atrac-cache-mib","2048","--compact-audio","--native-avc-fast","--cache-prefetch","--stable-abi","--touch-hud","--audio-cadence","--packed-audio","--ordered-audio"));
            profile.SelectedIndex=profile.Items.Count-1;
            if(bundledNative) {
                bool pcmDefault=false;
                try {
                    string config=Path.Combine(bundledSource,"DEFAULT_PROFILE.txt");
                    pcmDefault=File.Exists(config) && File.ReadAllText(config,Encoding.UTF8).Trim()=="v200";
                } catch(IOException) {}
                for(int i=0;i<profile.Items.Count;++i) {
                    Profile candidate=(Profile)profile.Items[i];
                    int n=Array.IndexOf(candidate.Flags,"--v196-native-profile");
                    bool pcm=Array.IndexOf(candidate.Flags,"--v198-pcm-bulk")>=0;
                    if(n>=0 && n+1<candidate.Flags.Length && candidate.Flags[n+1]=="v190" && pcm==pcmDefault && Array.IndexOf(candidate.Flags,"--v313-native")<0 && Array.IndexOf(candidate.Flags,"--v365-native")<0 && Array.IndexOf(candidate.Flags,"--v451-native")<0 && Array.IndexOf(candidate.Flags,"--v465-native")<0 && Array.IndexOf(candidate.Flags,"--v474-native")<0 && Array.IndexOf(candidate.Flags,"--v503-native")<0 && Array.IndexOf(candidate.Flags,"--v523-native")<0 && Array.IndexOf(candidate.Flags,"--v539-native")<0){profile.SelectedIndex=i;break;}
                }
            }
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v313") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--v313-native")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v365") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--v365-native")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v451") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--v451-native")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v465") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--v465-native")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v474") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--v474-native")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v503") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--v503-native")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v539") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--v539-native")>=0) {profile.SelectedIndex=i;break;}
                } else if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v523") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--v523-native")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v692") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--cache-prefetch")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v760") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--stable-abi")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v790") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--touch-hud")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v820") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--audio-cadence")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v828") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--packed-audio")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            try {
                if(bundledNative && File.Exists(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt")) && File.ReadAllText(Path.Combine(bundledSource,"DEFAULT_PROFILE.txt"),Encoding.UTF8).Trim()=="v935") {
                    for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--ordered-audio")>=0) {profile.SelectedIndex=i;break;}
                }
            } catch(IOException) {}
            table.Controls.Add(profile,1,5); table.SetColumnSpan(profile,2);
            AddLabel(table,"Modo de build",6);
            buildMode.DropDownStyle=ComboBoxStyle.DropDownList;buildMode.Dock=DockStyle.Fill;
            buildMode.Items.AddRange(new object[]{"Automático — reutilizar caches compatíveis","Atualização — exige recursos verificados","Limpa — reconstruir tudo"});
            buildMode.SelectedIndex=0;table.Controls.Add(buildMode,1,6);table.SetColumnSpan(buildMode,2);
            AddLabel(table,"Compilação",7);
            var jobsPanel=new FlowLayoutPanel { Dock=DockStyle.Fill, WrapContents=false };
            jobs.Minimum=1; jobs.Maximum=8; jobs.Value=2; jobs.Width=65;
            jobsPanel.Controls.Add(jobs); jobsPanel.Controls.Add(new Label { Text="tarefas simultâneas (2 recomendado para 8 GB de RAM)", AutoSize=true, Margin=new Padding(5,5,0,0) });
            table.Controls.Add(jobsPanel,1,7); table.SetColumnSpan(jobsPanel,2);
            SetupButton(build,"GERAR");
            build.BackColor=Color.FromArgb(23,147,89); build.ForeColor=Color.White; build.Font=new Font(Font,FontStyle.Bold);
            build.Click+=async delegate { await Build(); }; table.Controls.Add(build,0,8);
            SetupButton(cancel,"Cancelar");cancel.Enabled=false;cancel.Click+=delegate {RequestCancellation();};table.Controls.Add(cancel,1,8);
            SetupButton(openOutput,"Abrir saída");
            openOutput.Enabled=true;
            openOutput.Click+=delegate {
                try {
                    string folder=outputFolder;
                    if(String.IsNullOrEmpty(folder)||!Directory.Exists(folder))
                        folder=OutputRoot();
                    Directory.CreateDirectory(folder);
                    Process.Start("explorer.exe",Quote(folder));
                } catch(Exception ex) {MessageBox.Show(this,ex.Message,"Pasta de saída");}
            };
            table.Controls.Add(openOutput,2,8);
            progress.Dock=DockStyle.Fill; progress.Style=ProgressBarStyle.Blocks; table.Controls.Add(progress,0,9); table.SetColumnSpan(progress,3);
            log.Multiline=true; log.ReadOnly=true; log.WordWrap=false; log.ScrollBars=ScrollBars.Both; log.Dock=DockStyle.Fill;
            log.Font=new Font("Consolas",9f); log.BackColor=Color.FromArgb(15,17,23); log.ForeColor=Color.FromArgb(202,213,223);
            table.Controls.Add(log,0,10); table.SetColumnSpan(log,3);
            status.Text="Portable: ferramentas locais incluídas. Sem instalação, Docker ou WSL."; status.Dock=DockStyle.Fill; status.ForeColor=Color.FromArgb(180,190,205);
            table.Controls.Add(status,0,11); table.SetColumnSpan(status,3);
            Controls.Add(table);
            timer.Interval=150; timer.Tick+=delegate { Drain(); }; timer.Start();
            FormClosing+=delegate(object sender, FormClosingEventArgs e) { if(busy) { e.Cancel=true; RequestCancellation(); } };
        }

        static string NormalizeWindowsPath(string value) {
            if(String.IsNullOrWhiteSpace(value))return null;
            value=value.Trim().Trim('"');
            if(value.Length>=3 && value[0]=='/' && Char.IsLetter(value[1]) && value[2]=='/')
                value=Char.ToUpperInvariant(value[1])+":\\"+value.Substring(3).Replace('/','\\');
            try { return Path.GetFullPath(value); } catch { return null; }
        }
        static bool DevkitComplete(string path) {
            return !String.IsNullOrEmpty(path) &&
                File.Exists(Path.Combine(path,"devkitARM","bin","arm-none-eabi-gcc.exe")) &&
                File.Exists(Path.Combine(path,"cmake","3DS.cmake"));
        }
        static string DetectDevkitPro(string selected) {
            var paths=new List<string>();
            if(!String.IsNullOrWhiteSpace(selected))paths.Add(selected);
            paths.Add(Environment.GetEnvironmentVariable("DEVKITPRO"));
            string arm=NormalizeWindowsPath(Environment.GetEnvironmentVariable("DEVKITARM"));
            if(arm!=null) {
                var parent=Directory.GetParent(arm.TrimEnd(Path.DirectorySeparatorChar,Path.AltDirectorySeparatorChar));
                if(parent!=null)paths.Add(parent.FullName);
            }
            paths.Add(@"C:\devkitPro");
            paths.Add(@"C:\msys64\opt\devkitpro");
            foreach(var drive in DriveInfo.GetDrives()) {
                try {
                    if(drive.DriveType!=DriveType.Fixed || !drive.IsReady)continue;
                    paths.Add(Path.Combine(drive.RootDirectory.FullName,"devkitPro"));
                    paths.Add(Path.Combine(drive.RootDirectory.FullName,"msys64","opt","devkitpro"));
                } catch(IOException) {} catch(UnauthorizedAccessException) {}
            }
            foreach(var candidate in paths) {
                string normalized=NormalizeWindowsPath(candidate);
                if(DevkitComplete(normalized))return normalized;
                // Allow selecting the actual devkitARM folder by mistake.
                if(normalized!=null && Path.GetFileName(normalized.TrimEnd(Path.DirectorySeparatorChar,Path.AltDirectorySeparatorChar)).Equals("devkitARM",StringComparison.OrdinalIgnoreCase)) {
                    var parent=Directory.GetParent(normalized.TrimEnd(Path.DirectorySeparatorChar,Path.AltDirectorySeparatorChar));
                    if(parent!=null && DevkitComplete(parent.FullName))return parent.FullName;
                }
            }
            return NormalizeWindowsPath(selected)??@"C:\devkitPro";
        }
        static string DevkitProblem(string path) {
            string compiler=Path.Combine(path,"devkitARM","bin","arm-none-eabi-gcc.exe");
            string cmake=Path.Combine(path,"cmake","3DS.cmake");
            return "SDK 3DS incompleto ou pasta incorreta.\n\n"+path+"\n"+
                (File.Exists(compiler)?"OK: ":"FALTA: ")+"devkitARM\\bin\\arm-none-eabi-gcc.exe\n"+
                (File.Exists(cmake)?"OK: ":"FALTA: ")+"cmake\\3DS.cmake\n\n"+
                "Se já instalou devkitPro, abra o MSYS do devkitPro e execute:\n"+
                "pacman -S --needed 3ds-dev\n\n"+
                "Caso contrário, instale o SDK oficial com 3DS Development:\nhttps://github.com/devkitPro/installer/releases";
        }

        static string DetectRoot(string variable,string fallback,params string[] components) {
            foreach(string candidate in new[]{Environment.GetEnvironmentVariable(variable),fallback}) {
                if(String.IsNullOrWhiteSpace(candidate))continue;
                string path=candidate;
                foreach(string component in components)path=Path.Combine(path,component);
                if(File.Exists(path))return candidate;
            }
            return fallback;
        }
        void ChooseFolder(TextBox field,string description) {
            using(var d=new FolderBrowserDialog { Description=description,ShowNewFolderButton=false }) {
                if(Directory.Exists(field.Text))d.SelectedPath=field.Text;
                if(d.ShowDialog(this)==DialogResult.OK)field.Text=d.SelectedPath;
            }
        }
        void AddLabel(TableLayoutPanel t,string text,int row) {
            t.Controls.Add(new Label {Text=text,Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft},0,row);
        }
        void SetupButton(Button b,string title) {
            b.Text=title;b.Dock=DockStyle.Fill;b.FlatStyle=FlatStyle.Flat;b.BackColor=Color.FromArgb(51,61,76);b.ForeColor=Color.White;b.Margin=new Padding(4,2,4,7);
        }

        // Windows command-line quoting: no user paths are interpolated into shell code.
        static string Quote(string s) {
            if(s.Length>0 && s.IndexOfAny(new[]{' ','\t','\n','\v','"'})<0) return s;
            var r=new StringBuilder("\"");int slashes=0;
            foreach(char c in s) {
                if(c=='\\') { slashes++; continue; }
                if(c=='"') { r.Append('\\',slashes*2+1);r.Append('"'); }
                else { r.Append('\\',slashes);r.Append(c); }
                slashes=0;
            }
            r.Append('\\',slashes*2);r.Append('"');return r.ToString();
        }
        void Write(string value) {
            events.Enqueue(value);
            lock(logLock) { if(logWriter!=null) logWriter.WriteLine(value); }
        }
        void Drain() {
            var b=new StringBuilder();string line;int count=0;
            while(count++<500 && events.TryDequeue(out line)) b.AppendLine(line);
            if(b.Length==0)return;
            if(log.TextLength>90000) { log.Select(0,log.TextLength-60000);log.SelectedText=""; }
            log.AppendText(b.ToString());log.SelectionStart=log.TextLength;log.ScrollToCaret();
        }
        string Run(string exe, string[] args, Dictionary<string,string> environment=null) {
            if(cancelRequested)throw new OperationCanceledException();
            var list=new List<string>();foreach(string a in args)list.Add(Quote(a));
            Write("> "+exe+" "+String.Join(" ",list));
            var info=new ProcessStartInfo(exe,String.Join(" ",list)) {
                UseShellExecute=false,CreateNoWindow=true,RedirectStandardInput=true,RedirectStandardOutput=true,RedirectStandardError=true,WorkingDirectory=Environment.GetFolderPath(Environment.SpecialFolder.UserProfile)
            };
            if(environment!=null)foreach(var pair in environment)info.EnvironmentVariables[pair.Key]=pair.Value;
            using(var p=new Process { StartInfo=info }) {
                var stdout=new StringBuilder();
                p.OutputDataReceived+=delegate(object sender,DataReceivedEventArgs e) { if(e.Data!=null) { if(stdout.Length<65536)stdout.AppendLine(e.Data);Write(e.Data); if(e.Data=="PSPR_SAFE_TO_CANCEL"){packageBusy=false;if(cancelRequested)Task.Run((Action)StopActive);} } };
                p.ErrorDataReceived+=delegate(object sender,DataReceivedEventArgs e) { if(e.Data!=null)Write(e.Data); };
                try { lock(processLock){if(cancelRequested)throw new OperationCanceledException();packageBusy=exe.EndsWith("bash.exe",StringComparison.OrdinalIgnoreCase);p.Start();activeProcess=p;} } catch(Exception ex) { throw new InvalidOperationException("Não foi possível iniciar "+exe+". Verifique a instalação e o PATH.",ex); }
                p.BeginOutputReadLine();p.BeginErrorReadLine();p.StandardInput.Close();p.WaitForExit();
                lock(processLock){activeProcess=null;packageBusy=false;}
                if(cancelRequested)throw new OperationCanceledException();
                if(p.ExitCode!=0)throw new InvalidOperationException(exe+" falhou (código "+p.ExitCode+"). Consulte o log.");
                return stdout.ToString();
            }
        }

        internal bool CheckV523Ui() {return CheckOutputUi() && profile.SelectedItem is Profile && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--v523-native")>=0;}
        internal bool CheckV539Ui() {return CheckOutputUi() && profile.SelectedItem is Profile && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--v539-native")>=0;}
        internal bool CheckV828Ui() {
            return CheckV820Ui() && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--packed-audio")>=0;
        }
        internal bool CheckV935Ui() {
            // The verified V828 profile remains default. Validate the opt-in
            // original-audio search profile without promoting its FPS.
            if(!CheckV828Ui() || Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--ordered-audio")>=0) return false;
            for(int i=0;i<profile.Items.Count;i++) if(Array.IndexOf(((Profile)profile.Items[i]).Flags,"--ordered-audio")>=0) {
                profile.SelectedIndex=i;
                return CheckV828Ui() && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--ordered-audio")>=0;
            }
            return false;
        }
        internal bool CheckV820Ui() {
            return CheckV790Ui() && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--audio-cadence")>=0;
        }
        internal bool CheckV790Ui() {
            return CheckV760Ui() && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--touch-hud")>=0;
        }
        internal bool CheckV760Ui() {
            return CheckV692Ui() && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--stable-abi")>=0;
        }
        internal bool CheckV692Ui() {
            var selected=profile.SelectedItem as Profile;
            if(selected==null || Array.IndexOf(selected.Flags,"--cache-prefetch")<0)return false;
            return Array.IndexOf(selected.Flags,"--compact-audio")>=0 && Array.IndexOf(selected.Flags,"--native-avc-fast")>=0 && Array.IndexOf(selected.Flags,"--v539-native")>=0;
        }
        internal bool CheckV672Ui() {
            if(!CheckV642Ui())return false;
            foreach(object x in profile.Items) {
                var candidate=x as Profile;if(candidate==null)continue;
                if(Array.IndexOf(candidate.Flags,"--compact-audio")>=0 && Array.IndexOf(candidate.Flags,"--native-avc-fast")>=0 && Array.IndexOf(candidate.Flags,"--v539-native")>=0)return true;
            }
            return false;
        }
        internal bool CheckV642Ui() {
            if(!CheckV608Ui())return false;
            foreach(object x in profile.Items) {
                var candidate=x as Profile;if(candidate==null)continue;
                int n=Array.IndexOf(candidate.Flags,"--atrac-cache-mib");
                if(Array.IndexOf(candidate.Flags,"--compact-audio")>=0 && Array.IndexOf(candidate.Flags,"--v539-native")>=0 && n>=0 && n+1<candidate.Flags.Length && candidate.Flags[n+1]=="2048")return true;
            }
            return false;
        }
        internal bool CheckV608Ui() {
            if(!CheckV539Ui())return false;
            foreach(object x in profile.Items) {
                var candidate=x as Profile;if(candidate==null)continue;
                int n=Array.IndexOf(candidate.Flags,"--atrac-cache-mib");
                if(Array.IndexOf(candidate.Flags,"--exact-textures")>=0 && Array.IndexOf(candidate.Flags,"--v539-native")>=0 && n>=0 && n+1<candidate.Flags.Length && candidate.Flags[n+1]=="256")return true;
            }
            return false;
        }

        internal bool CheckV503Ui() {return CheckOutputUi() && profile.SelectedItem is Profile && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--v503-native")>=0;}
        internal bool CheckV474Ui() {return CheckOutputUi() && profile.SelectedItem is Profile && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--v474-native")>=0;}
        internal bool CheckV465Ui() {return CheckOutputUi() && profile.SelectedItem is Profile && Array.IndexOf(((Profile)profile.SelectedItem).Flags,"--v465-native")>=0;}
        internal bool CheckOutputUi() {return openOutput.Enabled && !cancel.Enabled && buildMode.Items.Count==3 && !OutputRoot().StartsWith(source.Text+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase);}

        internal bool CheckSubprocess(string python,string script) {
            return Run(python,new[]{script}).Contains("SUBPROCESS_CHECK_OK");
        }

        static string OutputRoot() {return Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"output-incremental");}

        async Task Build() {
            if(busy)return;
            string image, root, toolchain, shell;
            try {
                image=Path.GetFullPath(iso.Text.Trim()); root=Path.GetFullPath(source.Text.Trim());
                toolchain=Path.GetFullPath(dkp.Text.Trim()); shell=Path.Combine(Path.GetFullPath(msys.Text.Trim()),"usr","bin","bash.exe");
                if(!File.Exists(shell))throw new ArgumentException("MSYS2 não encontrado. Instale em C:\\msys64 ou selecione a pasta correta.");
                if(!DevkitComplete(toolchain)) {
                    var found=DetectDevkitPro(toolchain);
                    if(DevkitComplete(found)){toolchain=found;dkp.Text=found;}
                    else throw new ArgumentException(DevkitProblem(toolchain));
                }
                if(root.Contains(" ") || toolchain.Contains(" "))throw new ArgumentException("Escolha caminhos sem espaços para código-fonte e devkitPro (necessário para a build FFmpeg). A ISO pode conter espaços.");
                if(!File.Exists(image)||new FileInfo(image).Length==0||!String.Equals(Path.GetExtension(image),".iso",StringComparison.OrdinalIgnoreCase)) throw new ArgumentException("Selecione um arquivo ISO válido.");
                if(String.Equals(root,Path.GetPathRoot(root),StringComparison.OrdinalIgnoreCase))throw new ArgumentException("Escolha uma subpasta para o código-fonte.");
            } catch(Exception ex) { MessageBox.Show(this,ex.Message,"Entrada inválida");return; }
            Profile picked=(Profile)profile.SelectedItem;int threads=(int)jobs.Value;
            bool localNative=Array.IndexOf(picked.Flags,"--v196-native-profile")>=0;
            string mode=new[]{"auto","3dsx-only","clean"}[buildMode.SelectedIndex];
            cancelRequested=false;packageBusy=false;
            busy=true;outputFolder=null;SetEnabled(false);log.Clear();progress.Style=ProgressBarStyle.Marquee;status.Text="Preparando ambiente de compilação...";
            string logPath="";
            try {
                string logs=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"logs");
                Directory.CreateDirectory(logs);logPath=Path.Combine(logs,DateTime.Now.ToString("yyyyMMdd-HHmmss-fff")+".txt");
                lock(logLock)logWriter=new StreamWriter(logPath,false,new UTF8Encoding(false)){AutoFlush=true};
                string result=await Task.Run(delegate {
                    Write("Builder V935 — HUD e busca de áudio ARM11 otimizada");Write("ISO: "+image);Write("Perfil: "+picked.Label);
                    Write("devkitPro: "+toolchain); Write("MSYS2: "+shell);
                    if(localNative) {
                        if(!File.Exists(Path.Combine(root,"tools","psp_builder_pair_v196.py")) ||
                           !File.Exists(Path.Combine(root,"tools","psp_sd_layout_v200.py")) ||
                           !File.Exists(Path.Combine(root,"third_party","P3P3DS","CMakeLists.txt")))
                            throw new InvalidOperationException("Selecione o código-fonte local completo do perfil nativo. Não será baixada uma versão anterior.");
                        Write("Perfil local: código-fonte selecionado sem atualizar ou substituir arquivos locais.");
                    } else {
                    Run("git",new[]{"--version"});
                    Directory.CreateDirectory(Path.GetDirectoryName(root));
                    if(!Directory.Exists(root)||Directory.GetFileSystemEntries(root).Length==0)
                        Run("git",new[]{"clone","--recursive","--branch",Branch,Repo,root});
                    if(!File.Exists(Path.Combine(root,"tools","build_new3ds_windows.sh")))throw new InvalidOperationException("A pasta não contém o builder corrigido. Escolha uma pasta vazia.");
                    string current=Run("git",new[]{"-C",root,"rev-parse","--abbrev-ref","HEAD"}).Trim();
                    if(current=="performance/ge-fast-v43") {
                        Write("Atualizando checkout V43 existente, sem apagar caches.");
                        Run("git",new[]{"-C",root,"fetch","origin",Branch});
                        Run("git",new[]{"-C",root,"checkout","-b",Branch,"FETCH_HEAD"});
                        current=Run("git",new[]{"-C",root,"rev-parse","--abbrev-ref","HEAD"}).Trim();
                    }
                    if(current!=Branch)throw new InvalidOperationException("A pasta usa a branch "+current+". Escolha uma pasta vazia para a branch New3DS.");
                    // Preserve local changes; only fast-forward, never reset or stash user edits.
                    Run("git",new[]{"-C",root,"pull","--ff-only","origin",Branch});
                    Write("Revisão: "+Run("git",new[]{"-C",root,"rev-parse","HEAD"}).Trim());
                    Run("git",new[]{"-C",root,"submodule","update","--init","--recursive"});
                    }
                    // Native MSYS2/UCRT64 shell; no containers or VM. All paths are arguments, never shell interpolation.
                    var env=new Dictionary<string,string>{{"MSYSTEM","UCRT64"},{"MSYS2_PATH_TYPE","strict"},{"CHERE_INVOKING","1"}};
                    // Bundled root is self-contained, never update or download packages during build.
                    string msysRoot=Path.GetDirectoryName(Path.GetDirectoryName(Path.GetDirectoryName(shell)));
                    if(File.Exists(Path.Combine(msysRoot,"psprecomp-offline","download-sha256.txt")))env["PSPRECOMP_OFFLINE"]="1";
                    else throw new InvalidOperationException("Pacote portátil incompleto: extraia o msys64 e seus arquivos junto ao builder.");
                    var args=new List<string>{"--login","-c","cd \"$(cygpath -u \"$1\")\"; shift; bash tools/build_new3ds_windows.sh \"$@\"","--",root,toolchain,image,"--jobs",threads.ToString()};
                    args.AddRange(picked.Flags);args.AddRange(new[]{"--build-mode",mode});
                    string baseDir=Path.GetFullPath(OutputRoot());
                    Directory.CreateDirectory(baseDir);
                    string receipt=Path.Combine(baseDir,"result-"+Guid.NewGuid().ToString("N")+".txt");
                    args.AddRange(new[]{"--out",baseDir,"--result-file",receipt});
                    string found;
                    try {
                        Run(shell,args.ToArray(),env);
                        if(!File.Exists(receipt))throw new IOException("Compilação sem recibo de saída; nenhuma build antiga será usada.");
                        found=Path.GetFullPath(File.ReadAllText(receipt,Encoding.UTF8).Trim());
                        if(!found.StartsWith(baseDir+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase) ||
                           !found.EndsWith(".3dsx",StringComparison.OrdinalIgnoreCase) || !File.Exists(found) ||
                           new FileInfo(found).Length==0 || !File.Exists(Path.ChangeExtension(found,".json")))
                            throw new IOException("Recibo inválido: não foi encontrado um novo 3DSX com manifesto.");
                        if(localNative && (!File.Exists(Path.ChangeExtension(found,".cia")) || new FileInfo(Path.ChangeExtension(found,".cia")).Length==0))
                            throw new IOException("Perfil nativo sem CIA verificado.");
                        if(localNative) {
                            string sdReceipt=Path.ChangeExtension(found,".sd-layout.txt");
                            if(!File.Exists(sdReceipt))throw new IOException("Perfil nativo sem recibo da pasta SD.");
                            string sdName=File.ReadAllText(sdReceipt,Encoding.UTF8).Trim();
                            if(String.IsNullOrEmpty(sdName) || Path.GetFileName(sdName)!=sdName || sdName=="." || sdName=="..")
                                throw new IOException("Recibo SD inválido.");
                            string sdDir=Path.Combine(Path.GetDirectoryName(found),sdName);
                            if(!File.Exists(Path.Combine(sdDir,"SD-manifest.json")))throw new IOException("Pasta SD não verificada.");
                        }
                        return found;
                    } finally { if(File.Exists(receipt))File.Delete(receipt); }
                });
                if(cancelRequested)throw new OperationCanceledException();
                outputFolder=Path.GetDirectoryName(result);
                status.Text="Concluído: "+Path.GetFileName(result);
                Write("3DSX: "+result);
                bool packed=Array.IndexOf(picked.Flags,"--revision")>=0;
                int revisionIndex=Array.IndexOf(picked.Flags,"--revision");
                int selectedRevision=0;
                bool loose=revisionIndex>=0 && revisionIndex+1<picked.Flags.Length && Int32.TryParse(picked.Flags[revisionIndex+1],out selectedRevision) && selectedRevision>=30;
                if(loose && (!Directory.Exists(Path.Combine(outputFolder,"resources")) || !File.Exists(Path.Combine(outputFolder,"resources.index")))) throw new IOException("Pasta de recursos ausente.");
                if(packed && !loose && !File.Exists(Path.Combine(outputFolder,"resources.pak"))) throw new IOException("Pacote de recursos ausente.");
                string instructions=loose?"Copie a pasta resources e o arquivo resources.index para SD:/3ds/psp-iso/. Sem ISO. GPU experimental; para compatibilidade, crie v30-reference.flag na mesma pasta.":packed?"Copie resources.pak para SD:/3ds/psp-iso/. A ISO não é necessária.":"Copie a ISO original para SD:/3ds/psp-iso/.";
                if(Array.IndexOf(picked.Flags,"--native-resolution")>=0) instructions+="\nV69: tela 400x240, framebuffer PSP completo, sem redução de efeitos/iluminação; flags antigas de resolução reduzida são ignoradas." ;
                if(Array.IndexOf(picked.Flags,"--v129-snapshot-overlap")>=0) {
                    string flagsFolder=Path.Combine(outputFolder,Path.GetFileNameWithoutExtension(result)+"-sd-flags");
                    if(!Directory.Exists(flagsFolder))throw new IOException("Perfil experimental sem arquivos de ativação.");
                    instructions+="\nV129 experimental: copie somente os arquivos .flag de "+flagsFolder+" para SD:/3ds/psp-iso/. Remova-os para voltar ao modo síncrono; use apenas New 3DS e mantenha os recursos originais. FPS no hardware ainda não confirmado.";
                }
                if(selectedRevision>=41 && Array.IndexOf(picked.Flags,"--native-resolution")<0) instructions+="\nV41.2: crie v42-half-resolution.flag no SD para renderizar 240x136 (experimental); remova para qualidade normal.\nV41: use hot-pc-time-profile.flag no SD para medir o custo por PC; copie hot-pc-time-profile.txt ao lado da ISO para a recompilação guiada por tempo.";
                if(selectedRevision>=39) instructions+="\nV39: copie native-geometry.bin se gerado. Para criar o banco local, use v39-capture.flag no SD, jogue e saia normalmente; copie native-geometry.raw ao lado da ISO e execute o builder novamente. O cache de SD usa o núcleo 2 com fallback síncrono.";
                if(selectedRevision>=32) instructions+="\nSe houver native-textures.raw ao lado da ISO, o builder gera native-textures.bin. Copie esse banco somente se o log confirmar a conversão. Sem ele a renderização original continua disponível. Na V33 o banco é mantido em RAM dentro do limite de memória.";
                if(selectedRevision>=42 && Array.IndexOf(picked.Flags,"--native-resolution")<0) instructions+="\nV42: use o arquivo 3DSX identificado pelo nome do jogo e versão, sem renomear. Apague o executável antigo do SD antes de iniciar. Perfil Desempenho ativa 240x136 e iluminação simplificada de modelos texturizados sem flags; perfil Qualidade mantém o visual original.";
                if(selectedRevision>=44 && Array.IndexOf(picked.Flags,"--native-resolution")<0) instructions+="\nV44: modo Turbo reduz pequenos efeitos translúcidos; use o perfil Desempenho se houver problemas gráficos, ou v44-effects-reference.flag no SD." ;
                if(localNative) {
                    string sdName=File.ReadAllText(Path.ChangeExtension(result,".sd-layout.txt"),Encoding.UTF8).Trim();
                    outputFolder=Path.Combine(outputFolder,sdName);
                    instructions+="\nPasta pronta para copiar ao SD: "+outputFolder+"\nO botão Abrir saída abre essa pasta. Modo Atualização mantém os recursos existentes.";
                }
                if(Array.IndexOf(picked.Flags,"--v365-native")>=0)
                    instructions+="\nV365: preserve a resolução nativa; a pasta SD inclui as oito flags verificadas, incluindo v365-snapshot-burst.flag com P. Faça backup das flags antigas. 30 FPS no console físico ainda não foram comprovados.";
                if(Array.IndexOf(picked.Flags,"--v465-native")>=0)
                    instructions+="\nV465: AOT O3 + GCSE; 20 flags verificadas, resolução nativa, quarto núcleo opcional. FPS físico ainda não confirmado.";
                if(Array.IndexOf(picked.Flags,"--v539-native")>=0)
                    instructions+="\nV581: áudio original pré-convertido localmente; se disponível, 30 flags. Sem cache, usa o decodificador original. Para desativar somente o cache, remova v578-atrac-fast.flag. FPS físico não confirmado.";
                    if(Array.IndexOf(picked.Flags,"--native-avc-fast")>=0)instructions+="\nV672: conversão AVC nativa exata, com teste Azahar repetido; resolução original preservada. Remova apenas a flag v670-avc-native-row.flag para comparar o caminho anterior.";
                    if(Array.IndexOf(picked.Flags,"--cache-prefetch")>=0)instructions+="\nV692: leitura antecipada do cache original quando o worker é permitido; fallback síncrono. Remova apenas v690-cache-prefetch.flag para comparar.";
                    if(Array.IndexOf(picked.Flags,"--compact-audio")>=0)instructions+="\nV642: áudio local compacto sem perdas. Use Automático/completo. Copie a pasta atrac-cache nova para o SD; preserve saves, ISO e recursos. Se houver cache .apc antigo, só remova esse cache após confirmar a nova pasta .apz.";
                    if(Array.IndexOf(picked.Flags,"--exact-textures")>=0)instructions+="\nV608: banco local de texturas exatas e áudio ampliado. Use Automático/completo. Remova v606-exact-textures.flag para voltar à textura original em tempo real.";
                if(Array.IndexOf(picked.Flags,"--v523-native")>=0)
                    instructions+="\nV523: 28 flags, primitivas diretas PICA200 e limite de índices físico. Teste experimental; preserva resolução nativa. Para referência, use V503 ou remova as duas novas flags. FPS físico ainda não confirmado.";
                if(Array.IndexOf(picked.Flags,"--v503-native")>=0)
                    instructions+="\nV503: 26 flags, cache de vértices bruto, áudio compacto/compartilhado e core3 adaptativo. Perfil experimental; preservar recursos e saves. FPS físico ainda não confirmado.";
                if(Array.IndexOf(picked.Flags,"--v474-native")>=0)
                    instructions+="\nV474: 22 flags, WAD ampliada, PCM original compacto e memória PSP compartilhada. Preserve os recursos e saves. Amostra o log boot-report.txt em caso de falha. Validação física pendente.";
                if(Array.IndexOf(picked.Flags,"--v451-native")>=0)
                    instructions+="\nV451: 20 flags verificadas, v450-core3-copy.flag com B. O quarto núcleo é opcional; sem acesso volta ao caminho anterior. Resolução nativa. FPS físico ainda não confirmado.";
                Write(instructions);
                MessageBox.Show(this,"3DSX gerado!\n\n"+result+"\n\n"+instructions+"\nBuild não equivale a validação no console.","Compilação concluída",MessageBoxButtons.OK,MessageBoxIcon.Information);
            } catch(Exception ex) {
                if(cancelRequested || ex is OperationCanceledException) {Write("Compilação cancelada.");status.Text="Cancelado. Caches completos preservados.";return;}
                Write("ERRO: "+ex.Message);
                status.Text="Falha. Veja o log.";
                MessageBox.Show(this,ex.Message+"\n\nLog: "+logPath,"Falha na compilação",MessageBoxButtons.OK,MessageBoxIcon.Error);
            } finally {
                lock(logLock){if(logWriter!=null){logWriter.Dispose();logWriter=null;}}
                busy=false;SetEnabled(true);progress.Style=ProgressBarStyle.Blocks;Drain();
            }
        }
        void SetEnabled(bool enabled) {
            iso.Enabled=source.Enabled=dkp.Enabled=msys.Enabled=selectIso.Enabled=selectSource.Enabled=selectDkp.Enabled=selectMsys.Enabled=profile.Enabled=jobs.Enabled=buildMode.Enabled=build.Enabled=enabled;
            cancel.Enabled=!enabled;
            openOutput.Enabled=true;
        }
    }

    static class TextBoxExtensions {
        public static void PlaceholderFallback(this TextBox t) { t.AccessibleDescription="Caminho da ISO original do PSP"; }
    }
}

