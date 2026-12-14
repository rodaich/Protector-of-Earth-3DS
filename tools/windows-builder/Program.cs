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
            Text="PSP Recomp Builder V44 • New 3DS Performance (sem Docker)";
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
            var title=new Label { Text="PSP RECOMP  /  NEW 3DS\nBuilder V44 • Performance • ISO local → 3DSX", Font=new Font("Segoe UI",15f,FontStyle.Bold), Dock=DockStyle.Fill, TextAlign=ContentAlignment.MiddleLeft, ForeColor=Color.FromArgb(111,230,164) };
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
            table.Controls.Add(source,1,2);
            SetupButton(selectSource,"Alterar pasta...");
            selectSource.Click+=delegate { using(var d=new FolderBrowserDialog { Description="Pasta para o código-fonte e as compilações", ShowNewFolderButton=true }) { if(Directory.Exists(source.Text)) d.SelectedPath=source.Text; if(d.ShowDialog(this)==DialogResult.OK) source.Text=d.SelectedPath; } };
            table.Controls.Add(selectSource,2,2);
            AddLabel(table,"devkitPro",3);
            dkp.Dock=DockStyle.Fill;
            dkp.Text=DetectRoot("DEVKITPRO",@"C:\devkitPro","devkitARM","bin","arm-none-eabi-gcc.exe");
            table.Controls.Add(dkp,1,3);SetupButton(selectDkp,"Alterar pasta...");
            selectDkp.Click+=delegate { ChooseFolder(dkp,"Pasta devkitPro (contendo devkitARM e libctru)"); };table.Controls.Add(selectDkp,2,3);
            AddLabel(table,"MSYS2",4);
            msys.Dock=DockStyle.Fill;
            msys.Text=DetectRoot("MSYS2_ROOT",@"C:\msys64","usr","bin","bash.exe");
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
            profile.SelectedIndex=profile.Items.Count-1; table.Controls.Add(profile,1,5); table.SetColumnSpan(profile,2);
            AddLabel(table,"Modo de build",6);
            buildMode.DropDownStyle=ComboBoxStyle.DropDownList;buildMode.Dock=DockStyle.Fill;
            buildMode.Items.AddRange(new object[]{"Automático — reutilizar caches compatíveis","Somente 3DSX — exige recursos verificados","Limpa — reconstruir tudo"});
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
            status.Text="Pré-requisitos: Git, devkitPro (3DS Development) e MSYS2 x64. Sem Docker/WSL."; status.Dock=DockStyle.Fill; status.ForeColor=Color.FromArgb(180,190,205);
            table.Controls.Add(status,0,11); table.SetColumnSpan(status,3);
            Controls.Add(table);
            timer.Interval=150; timer.Tick+=delegate { Drain(); }; timer.Start();
            FormClosing+=delegate(object sender, FormClosingEventArgs e) { if(busy) { e.Cancel=true; RequestCancellation(); } };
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

        internal bool CheckOutputUi() {return openOutput.Enabled && !cancel.Enabled && buildMode.Items.Count==3 && !OutputRoot().StartsWith(source.Text+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase);}

        internal bool CheckSubprocess(string python,string script) {
            return Run(python,new[]{script}).Contains("SUBPROCESS_CHECK_OK");
        }

        static string OutputRoot() {return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"PSPRecompBuilder","output-incremental");}

        async Task Build() {
            if(busy)return;
            string image, root, toolchain, shell;
            try {
                image=Path.GetFullPath(iso.Text.Trim()); root=Path.GetFullPath(source.Text.Trim());
                toolchain=Path.GetFullPath(dkp.Text.Trim()); shell=Path.Combine(Path.GetFullPath(msys.Text.Trim()),"usr","bin","bash.exe");
                if(!File.Exists(shell))throw new ArgumentException("MSYS2 não encontrado. Instale em C:\\msys64 ou selecione a pasta correta.");
                if(!File.Exists(Path.Combine(toolchain,"devkitARM","bin","arm-none-eabi-gcc.exe")) || !File.Exists(Path.Combine(toolchain,"cmake","3DS.cmake")))throw new ArgumentException("devkitPro com 3DS Development não encontrado. Instale e selecione a pasta correta.");
                if(root.Contains(" ") || toolchain.Contains(" "))throw new ArgumentException("Escolha caminhos sem espaços para código-fonte e devkitPro (necessário para a build FFmpeg). A ISO pode conter espaços.");
                if(!File.Exists(image)||new FileInfo(image).Length==0||!String.Equals(Path.GetExtension(image),".iso",StringComparison.OrdinalIgnoreCase)) throw new ArgumentException("Selecione um arquivo ISO válido.");
                if(String.Equals(root,Path.GetPathRoot(root),StringComparison.OrdinalIgnoreCase))throw new ArgumentException("Escolha uma subpasta para o código-fonte.");
            } catch(Exception ex) { MessageBox.Show(this,ex.Message,"Entrada inválida");return; }
            Profile picked=(Profile)profile.SelectedItem;int threads=(int)jobs.Value;
            string mode=new[]{"auto","3dsx-only","clean"}[buildMode.SelectedIndex];
            cancelRequested=false;packageBusy=false;
            busy=true;outputFolder=null;SetEnabled(false);log.Clear();progress.Style=ProgressBarStyle.Marquee;status.Text="Preparando ambiente de compilação...";
            string logPath="";
            try {
                string logs=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"PSPRecompBuilder","logs");
                Directory.CreateDirectory(logs);logPath=Path.Combine(logs,DateTime.Now.ToString("yyyyMMdd-HHmmss-fff")+".txt");
                lock(logLock)logWriter=new StreamWriter(logPath,false,new UTF8Encoding(false)){AutoFlush=true};
                string result=await Task.Run(delegate {
                    Write("Builder V44 — Performance");Write("ISO: "+image);Write("Perfil: "+picked.Label);
                    Run("git",new[]{"--version"});
                    Write("devkitPro: "+toolchain); Write("MSYS2: "+shell);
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
                    // Native MSYS2/UCRT64 shell; no containers or VM. All paths are arguments, never shell interpolation.
                    var env=new Dictionary<string,string>{{"MSYSTEM","UCRT64"},{"MSYS2_PATH_TYPE","strict"},{"CHERE_INVOKING","1"}};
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
                if(selectedRevision>=41) instructions+="\nV41.2: crie v42-half-resolution.flag no SD para renderizar 240x136 (experimental); remova para qualidade normal.\nV41: use hot-pc-time-profile.flag no SD para medir o custo por PC; copie hot-pc-time-profile.txt ao lado da ISO para a recompilação guiada por tempo.";
                if(selectedRevision>=39) instructions+="\nV39: copie native-geometry.bin se gerado. Para criar o banco local, use v39-capture.flag no SD, jogue e saia normalmente; copie native-geometry.raw ao lado da ISO e execute o builder novamente. O cache de SD usa o núcleo 2 com fallback síncrono.";
                if(selectedRevision>=32) instructions+="\nSe houver native-textures.raw ao lado da ISO, o builder gera native-textures.bin. Copie esse banco somente se o log confirmar a conversão. Sem ele a renderização original continua disponível. Na V33 o banco é mantido em RAM dentro do limite de memória.";
                if(selectedRevision>=42) instructions+="\nV42: use o arquivo 3DSX identificado pelo nome do jogo e versão, sem renomear. Apague o executável antigo do SD antes de iniciar. Perfil Desempenho ativa 240x136 e iluminação simplificada de modelos texturizados sem flags; perfil Qualidade mantém o visual original.";
                if(selectedRevision>=44) instructions+="\nV44: modo Turbo reduz pequenos efeitos translúcidos; use o perfil Desempenho se houver problemas gráficos, ou v44-effects-reference.flag no SD." ;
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

