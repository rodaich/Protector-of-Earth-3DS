#!/usr/bin/env python3
"""PS5-inspired Tkinter GUI for the Ben 10 native-port Builder."""
from __future__ import annotations
import math
import random
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

from ben10_builder import native_3dsx_artifact_exists, run_builder

BG = "#090b12"
PANEL = "#111521"
PANEL2 = "#171d2b"
WHITE = "#f4f6fb"
MUTED = "#a8afc0"
BLUE = "#7eb8ff"
CYAN = "#b9dcff"
LINE = "#343d50"

class BuilderApp(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("BEN 10 · PSP2CTR")
        self.geometry("960x720")
        self.minsize(820, 650)
        self.configure(bg=BG)
        self.iso = tk.StringVar()
        self.output = tk.StringVar(value=str(Path.cwd() / "Ben10_Builder_Output"))
        self.load_base = tk.StringVar(value="0x08804000")
        self.generate_aot = tk.BooleanVar(value=True)
        self.build_3ds = tk.BooleanVar(value=True)
        self.percent = tk.IntVar(value=0)
        self.stage = tk.StringVar(value="AGUARDANDO")
        self.detail = tk.StringVar(value="Selecione a ISO do jogo para iniciar.")
        self._build_ui()

    def _build_ui(self):
        style = ttk.Style(self)
        style.theme_use("clam")
        style.configure("TEntry", fieldbackground="#0d111b", foreground=WHITE,
                        insertcolor=WHITE, bordercolor=LINE, lightcolor=LINE, darkcolor=LINE)
        style.configure("TCheckbutton", background=PANEL, foreground=WHITE,
                        font=("Segoe UI", 10))
        style.map("TCheckbutton", background=[("active", PANEL)])
        style.configure("TButton", background="#26364f", foreground=WHITE,
                        padding=(12, 8), borderwidth=0, font=("Segoe UI", 9, "bold"))
        style.map("TButton", background=[("active", "#38577f"), ("disabled", "#252b37")])
        style.configure("Horizontal.TProgressbar", troughcolor="#252b39",
                        background=BLUE, bordercolor="#252b39", lightcolor=BLUE,
                        darkcolor=BLUE, thickness=13)

        shell = tk.Frame(self, bg=BG)
        shell.pack(fill="both", expand=True, padx=30, pady=22)

        # Starfield inspired by the supplied PS5 PSP theme reference.
        self.sky = tk.Canvas(shell, height=115, bg=BG, highlightthickness=0)
        self.sky.pack(fill="x")
        rng = random.Random(31)
        self._particles = []
        for _ in range(105):
            x, y = rng.randint(0, 960), rng.randint(0, 112)
            radius = rng.choice((1, 1, 2, 2, 3))
            color = rng.choice(("#293044", "#3b4051", "#55566a", "#6682a8"))
            particle_id = self.sky.create_oval(
                x-radius, y-radius, x+radius, y+radius,
                fill=color, outline=""
            )
            self._particles.append({
                "id": particle_id, "x": float(x), "y": float(y),
                "dx": rng.uniform(-0.22, 0.22),
                "dy": rng.uniform(-0.55, -0.12),
                "r": radius, "phase": rng.random() * math.tau,
            })
        # Wait for Tk geometry negotiation so particles use the real canvas size.
        self.after(60, self._animate_particles)

        # Keep the title above the moving starfield.
        self.sky.create_text(460, 39, text="P S 2 C T R", fill=WHITE,
                             font=("Segoe UI Light", 31), anchor="center")
        self.sky.create_text(460, 83, text="B E N  1 0   ·   N A T I V E  3 D S   B U I L D E R",
                             fill=MUTED, font=("Segoe UI", 9), anchor="center")

        panel = tk.Frame(shell, bg=PANEL, highlightbackground=LINE, highlightthickness=1)
        panel.pack(fill="both", expand=True)
        top = tk.Frame(panel, bg=PANEL)
        top.pack(fill="x", padx=24, pady=(20, 8))
        tk.Label(top, text="◉   BEN 10: PROTECTOR OF EARTH", bg=PANEL,
                 fg=WHITE, font=("Segoe UI", 15, "bold")).pack(anchor="w")
        tk.Label(top, text="PSP ISO  →  EXTRAÇÃO  →  AOT  →  ARM11 / 3DSX",
                 bg=PANEL, fg=MUTED, font=("Segoe UI", 9)).pack(anchor="w", pady=(4, 0))

        self._path(panel, "ISO ORIGINAL", self.iso, self._pick_iso, "PROCURAR")
        self._path(panel, "PASTA DE SAÍDA", self.output, self._pick_output, "PROCURAR")

        options = tk.Frame(panel, bg=PANEL)
        options.pack(fill="x", padx=24, pady=(8, 4))
        tk.Label(options, text="PRX LOAD BASE", bg=PANEL, fg=MUTED,
                 font=("Segoe UI", 8, "bold")).grid(row=0, column=0, sticky="w")
        ttk.Entry(options, textvariable=self.load_base, width=18).grid(row=0, column=1, padx=(12, 22), sticky="w")
        ttk.Checkbutton(options, text="Gerar código AOT", variable=self.generate_aot).grid(row=0, column=2, padx=8, sticky="w")
        ttk.Checkbutton(options, text="Compilar 3DSX", variable=self.build_3ds).grid(row=0, column=3, padx=8, sticky="w")

        action = tk.Frame(panel, bg=PANEL)
        action.pack(fill="x", padx=24, pady=13)
        self.run_button = ttk.Button(action, text="▶   INICIAR RECOMPILAÇÃO", command=self._start)
        self.run_button.pack(side="left")
        tk.Label(action, text="New Nintendo 3DS XL · ARM11", bg=PANEL,
                 fg=MUTED, font=("Segoe UI", 9)).pack(side="right", pady=8)

        progress_box = tk.Frame(panel, bg=PANEL2, highlightbackground=LINE, highlightthickness=1)
        progress_box.pack(fill="x", padx=24, pady=(2, 12))
        line = tk.Frame(progress_box, bg=PANEL2)
        line.pack(fill="x", padx=16, pady=(12, 4))
        tk.Label(line, textvariable=self.stage, bg=PANEL2, fg=WHITE,
                 font=("Segoe UI", 10, "bold")).pack(side="left")
        self.percent_label = tk.Label(line, text="0%", bg=PANEL2, fg=CYAN,
                                      font=("Segoe UI", 16, "bold"))
        self.percent_label.pack(side="right")
        self.bar = ttk.Progressbar(progress_box, maximum=100, variable=self.percent,
                                   mode="determinate", style="Horizontal.TProgressbar")
        self.bar.pack(fill="x", padx=16, pady=(3, 8))
        tk.Label(progress_box, textvariable=self.detail, bg=PANEL2, fg=MUTED,
                 font=("Segoe UI", 9), anchor="w").pack(fill="x", padx=16, pady=(0, 12))
        self.percent.trace_add("write", lambda *_: self.percent_label.configure(text=f"{self.percent.get()}%"))

        tk.Label(panel, text="LOG DE OPERAÇÃO", bg=PANEL, fg=MUTED,
                 font=("Segoe UI", 8, "bold")).pack(anchor="w", padx=24, pady=(4, 5))
        self.log = tk.Text(panel, height=10, wrap="word", bg="#080b12", fg="#dce5f5",
                           insertbackground=WHITE, relief="flat", bd=0,
                           font=("Consolas", 9), padx=12, pady=10)
        self.log.pack(fill="both", expand=True, padx=24, pady=(0, 20))
        self.log.insert("end",
            "Este Builder utiliza a ISO selecionada e não envia a imagem para a internet.\n"
            "O pacote portátil completo inclui o toolchain ARM11/3DS; não exige devkitPro instalado no Windows.\n"
            "Mantenha a pasta toolchain ao lado do executável e extraia o ZIP inteiro.\n"
            "A porcentagem acompanha as etapas reportadas pelo pipeline; etapas internas sem telemetria avançam por marcos.\n"
            "A compilação 3DSX não comprova que o jogo já inicia ou é jogável no console.\n")

    def _animate_particles(self):
        """Animate a subtle, continuously drifting starfield behind the UI."""
        if not self.winfo_exists():
            return
        width = max(1, self.sky.winfo_width())
        height = max(1, self.sky.winfo_height())
        for particle in self._particles:
            particle["x"] += particle["dx"]
            particle["y"] += particle["dy"]
            if particle["y"] < -4:
                particle["y"] = height + 3
                particle["x"] = random.uniform(0, width)
            if particle["x"] < -4:
                particle["x"] = width + 3
            elif particle["x"] > width + 4:
                particle["x"] = -3
            x, y, r = particle["x"], particle["y"], particle["r"]
            self.sky.coords(particle["id"], x-r, y-r, x+r, y+r)
        self.after(33, self._animate_particles)

    def _path(self, parent, label, var, command, button):
        row = tk.Frame(parent, bg=PANEL)
        row.pack(fill="x", padx=24, pady=6)
        tk.Label(row, text=label, width=18, anchor="w", bg=PANEL, fg=MUTED,
                 font=("Segoe UI", 8, "bold")).pack(side="left")
        ttk.Entry(row, textvariable=var).pack(side="left", fill="x", expand=True, padx=9)
        ttk.Button(row, text=button, command=command).pack(side="left")

    def _pick_iso(self):
        value = filedialog.askopenfilename(filetypes=[("PSP ISO", "*.iso"), ("All files", "*.*")])
        if value: self.iso.set(value)

    def _pick_output(self):
        value = filedialog.askdirectory()
        if value: self.output.set(value)

    def _progress(self, percent, stage, detail):
        def update():
            self.percent.set(max(self.percent.get(), min(100, int(percent))))
            self.stage.set(stage)
            self.detail.set(detail)
        self.after(0, update)

    def _start(self):
        if not self.iso.get():
            messagebox.showwarning("ISO necessária", "Selecione a ISO ULUS-10307 do seu jogo.")
            return
        self.run_button.configure(state="disabled")
        self.percent.set(0)
        self.stage.set("INICIALIZANDO")
        self.detail.set("Preparando análise e compilação...")
        self.log.insert("end", "\n▶ Nova execução iniciada.\n")
        threading.Thread(target=self._worker, daemon=True).start()

    def _worker(self):
        try:
            report = run_builder(Path(self.iso.get()), Path(self.output.get()),
                None, self.load_base.get(), self.generate_aot.get(),
                self.build_3ds.get(), progress=self._progress)
            status = report["build_status"]
            lines = [f"\nStatus: {status}",
                     f"DISC_ID: {report['game']['disc_id']}",
                     f"ISO SHA-256: {report['source_iso']['sha256']}",
                     f"Relatório mestre: {Path(self.output.get()) / 'BEN10-MASTER-DIAGNOSTIC.json'}"]
            if report.get("aot_codegen"):
                aot = report["aot_codegen"]
                lines.append(f"AOT: {aot.get('unique_emitted_instructions')} instruções · {aot.get('translation_units')} unidades")
                audit = aot.get("aot_unsupported_audit", {})
                lines.append(
                    f"Traps AOT: {audit.get('unsupported_instruction_count', 0)} brutos · "
                    f"{audit.get('actionable_unsupported_candidate_count', 0)} candidatos · "
                    f"{audit.get('actionable_unlowered_vfpu_candidate_count', 0)} VFPU/COP2"
                )
            native = report.get("native_3ds_build") or {}
            if native.get("artifact_3dsx"):
                lines.append(f"3DSX ARM11: {native['artifact_3dsx']}")
                lines.append(f"Proveniência: {native.get('provenance_report')}")
                lines.append(f"BOOT.BIN exigido no 3DS (SHA-256): {native.get('boot_elf_sha256', 'não informado')}")
            elif native.get("error"):
                lines.append(f"Falha 3DS: {native['error']}")
            lines.append("CIA: bloqueado até validação de primeiro boot no console.")
            self.after(0, lambda: self.log.insert("end", "\n".join(lines) + "\n"))
            if native_3dsx_artifact_exists(report):
                self._progress(100, "3DSX DA ISO GERADO", "Executável ARM11 criado a partir da ISO selecionada; falta validar no console.")
                warning = ("O Builder recompilou a ISO selecionada e gerou o 3DSX.\n\n"
                           "Atenção: isso confirma a compilação, não que o jogo já esteja jogável.\n"
                           "Copie também a mesma ISO para sdmc:/3ds/ben10/ no cartão SD.")
                self.after(0, lambda: messagebox.showinfo("3DSX gerado", warning))
            else:
                self._progress(self.percent.get(), "BUILD COM BLOQUEIO", status)
                self.after(0, lambda: messagebox.showwarning(
                    "Geração não concluída",
                    f"Status: {status}\\nRelatório mestre: BEN10-MASTER-DIAGNOSTIC.json na pasta de saída."
                ))
        except Exception as exc:
            self._progress(self.percent.get(), "ERRO", str(exc))
            self.after(0, lambda: self.log.insert("end", f"\nERRO: {exc}\n"))
            diagnostic = getattr(exc, "master_diagnostic_path", None)
            suffix = f"\\n\\nRelatório mestre: {diagnostic}" if diagnostic else "\\n\\nO relatório mestre não pôde ser gravado."
            self.after(0, lambda: messagebox.showerror("Falha no Builder", str(exc) + suffix))
        finally:
            self.after(0, lambda: self.run_button.configure(state="normal"))

if __name__ == "__main__":
    BuilderApp().mainloop()
