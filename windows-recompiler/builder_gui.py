#!/usr/bin/env python3
"""Tkinter GUI for the Ben 10 native-port Builder."""
from __future__ import annotations
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

from ben10_builder import BuilderError, run_builder

class BuilderApp(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Ben 10: Protector of Earth — 3DS Builder")
        self.geometry("820x590")
        self.minsize(760, 520)
        self.iso = tk.StringVar()
        self.output = tk.StringVar(value=str(Path.cwd() / "Ben10_Builder_Output"))
        self.load_base = tk.StringVar(value="0x08804000")
        self.generate_aot = tk.BooleanVar(value=True)
        self.build_3ds = tk.BooleanVar(value=True)
        self._build_ui()

    def _build_ui(self):
        root = ttk.Frame(self, padding=18)
        root.pack(fill="both", expand=True)
        ttk.Label(root, text="BEN 10 — NATIVE 3DS BUILDER",
                  font=("Segoe UI", 17, "bold")).pack(anchor="w")
        ttk.Label(root, text="Sua ISO ULUS10307 → BOOT.BIN próprio → AOT → jogo nativo ARM11 (.3dsx)",
                  font=("Segoe UI", 10)).pack(anchor="w", pady=(2, 14))
        self._path(root, "ISO original:", self.iso, self._pick_iso, "Selecionar ISO")
        self._path(root, "Pasta de saída:", self.output, self._pick_output, "Selecionar pasta")
        row = ttk.Frame(root); row.pack(fill="x", pady=6)
        ttk.Label(row, text="PRX load base:", width=19).pack(side="left")
        ttk.Entry(row, textvariable=self.load_base, width=18).pack(side="left")
        ttk.Label(row, text="Base experimental; ainda não validada no jogo real.").pack(side="left", padx=8)
        ttk.Checkbutton(root, text="Gerar código AOT com PSPRecomp após a análise",
                        variable=self.generate_aot).pack(anchor="w", pady=4)
        ttk.Checkbutton(root, text="Compilar automaticamente o executável ARM11 (.3dsx) com devkitPro",
                        variable=self.build_3ds).pack(anchor="w", pady=4)
        actions = ttk.Frame(root); actions.pack(fill="x", pady=8)
        self.run_button = ttk.Button(actions, text="RECOMPILAR ISO E GERAR BUILD 3DS",
                                     command=self._start)
        self.run_button.pack(side="left")
        self.log = tk.Text(root, height=18, wrap="word", font=("Consolas", 9))
        self.log.pack(fill="both", expand=True, pady=(8, 0))
        self.log.insert("end",
            "Este Builder não aplica patches do Persona 3 ao Ben 10.\n"
            "O PSPRecomp acompanha o pacote standalone do Builder.\n"
            "A AOT é gerada do BOOT.BIN extraído da ISO que você selecionou; unidades antigas são removidas.\n"
            "O Builder compila o alvo ben10_native_3dsx e rejeita o harness e arquivos .3dsx antigos.\n"
            "A ISO não é embutida: use no SD a mesma ISO indicada no native-build-provenance.json.\n"
            "O primeiro boot no New 3DS XL ainda precisa ser validado; linkagem não comprova gameplay.\n")

    def _path(self, parent, label, var, command, button):
        row = ttk.Frame(parent); row.pack(fill="x", pady=5)
        ttk.Label(row, text=label, width=19).pack(side="left")
        ttk.Entry(row, textvariable=var).pack(side="left", fill="x", expand=True, padx=7)
        ttk.Button(row, text=button, command=command).pack(side="left")

    def _pick_iso(self):
        value = filedialog.askopenfilename(filetypes=[("PSP ISO", "*.iso"), ("All files", "*.*")])
        if value: self.iso.set(value)

    def _pick_output(self):
        value = filedialog.askdirectory()
        if value: self.output.set(value)

    def _start(self):
        if not self.iso.get():
            messagebox.showwarning("ISO necessária", "Selecione a ISO ULUS-10307 do seu jogo.")
            return
        self.run_button.configure(state="disabled")
        self.log.insert("end", "\nIniciando validação e análise local...\n")
        threading.Thread(target=self._worker, daemon=True).start()

    def _worker(self):
        try:
            report = run_builder(Path(self.iso.get()), Path(self.output.get()),
                                 None, self.load_base.get(), self.generate_aot.get(), self.build_3ds.get())
            status = report["build_status"]
            text = (f"\nStatus: {status}\n"
                    f"DISC_ID: {report['game']['disc_id']}\n"
                    f"Relatório: {Path(self.output.get()) / 'ben10-builder-report.json'}\n")
            if report.get("aot_codegen"):
                aot = report["aot_codegen"]
                text += (f"AOT: {aot.get('unique_emitted_instructions')} instruções; "
                         f"{aot.get('translation_units')} unidades; "
                         f"{aot.get('import_wrappers')} wrappers de importação.\n")
            native = report.get("native_3ds_build") or {}
            if native.get("artifact_3dsx"):
                text += f"3DSX ARM11 do jogo: {native['artifact_3dsx']}\n"
                text += f"Proveniência/hash da ISO e BOOT.BIN: {native.get('provenance_report')}\n"
                text += "Copie para o SD a mesma ISO selecionada no Builder; o 3DSX não contém os arquivos da ISO.\n"
            elif native.get("error"):
                text += f"Build 3DS: {native['error']}\\nLog: {native.get('build_log')}\n"
            text += "CIA: aguardando validação do primeiro boot no console.\n"
            self.after(0, lambda: self.log.insert("end", text))
            self.after(0, lambda: messagebox.showinfo("Preparação concluída", status))
        except Exception as exc:
            self.after(0, lambda: self.log.insert("end", f"\nERRO: {exc}\n"))
            self.after(0, lambda: messagebox.showerror("Falha no Builder", str(exc)))
        finally:
            self.after(0, lambda: self.run_button.configure(state="normal"))

if __name__ == "__main__":
    BuilderApp().mainloop()
