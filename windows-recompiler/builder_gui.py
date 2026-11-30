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
        self.sdk = tk.StringVar()
        self.output = tk.StringVar(value=str(Path.cwd() / "Ben10_Builder_Output"))
        self.load_base = tk.StringVar(value="0x08804000")
        self.generate_aot = tk.BooleanVar(value=True)
        self._build_ui()

    def _build_ui(self):
        root = ttk.Frame(self, padding=18)
        root.pack(fill="both", expand=True)
        ttk.Label(root, text="BEN 10 — NATIVE 3DS BUILDER",
                  font=("Segoe UI", 17, "bold")).pack(anchor="w")
        ttk.Label(root, text="ISO PSP → validação ULUS10307 → análise PRX → AOT (PSPRecomp)",
                  font=("Segoe UI", 10)).pack(anchor="w", pady=(2, 14))
        self._path(root, "ISO original:", self.iso, self._pick_iso, "Selecionar ISO")
        self._path(root, "P3P3DS SDK ZIP:", self.sdk, self._pick_sdk, "Selecionar SDK")
        self._path(root, "Pasta de saída:", self.output, self._pick_output, "Selecionar pasta")
        row = ttk.Frame(root); row.pack(fill="x", pady=6)
        ttk.Label(row, text="PRX load base:", width=19).pack(side="left")
        ttk.Entry(row, textvariable=self.load_base, width=18).pack(side="left")
        ttk.Label(row, text="Valor inicial provisório; será validado no perfil Ben 10.").pack(side="left", padx=8)
        ttk.Checkbutton(root, text="Gerar código AOT com PSPRecomp após a análise",
                        variable=self.generate_aot).pack(anchor="w", pady=8)
        actions = ttk.Frame(root); actions.pack(fill="x", pady=8)
        self.run_button = ttk.Button(actions, text="ANALISAR ISO E PREPARAR AOT",
                                     command=self._start)
        self.run_button.pack(side="left")
        self.log = tk.Text(root, height=18, wrap="word", font=("Consolas", 9))
        self.log.pack(fill="both", expand=True, pady=(8, 0))
        self.log.insert("end",
            "Este Builder não aplica patches do Persona 3 ao Ben 10.\n"
            "O SDK anexado fornece o gerador AOT e bibliotecas do runtime P3P3DS.\n"
            "A saída .3dsx/.cia só será habilitada quando o runtime/HLE/renderizador Ben 10 estiver integrado.\n")

    def _path(self, parent, label, var, command, button):
        row = ttk.Frame(parent); row.pack(fill="x", pady=5)
        ttk.Label(row, text=label, width=19).pack(side="left")
        ttk.Entry(row, textvariable=var).pack(side="left", fill="x", expand=True, padx=7)
        ttk.Button(row, text=button, command=command).pack(side="left")

    def _pick_iso(self):
        value = filedialog.askopenfilename(filetypes=[("PSP ISO", "*.iso"), ("All files", "*.*")])
        if value: self.iso.set(value)

    def _pick_sdk(self):
        value = filedialog.askopenfilename(filetypes=[("Builder SDK ZIP", "*.zip"), ("All files", "*.*")])
        if value: self.sdk.set(value)

    def _pick_output(self):
        value = filedialog.askdirectory()
        if value: self.output.set(value)

    def _start(self):
        if not self.iso.get():
            messagebox.showwarning("ISO necessária", "Selecione a ISO ULUS-10307 do seu jogo.")
            return
        if self.generate_aot.get() and not self.sdk.get():
            messagebox.showwarning("SDK necessário", "Selecione o ZIP do P3P3DS Builder 0.3.3.")
            return
        self.run_button.configure(state="disabled")
        self.log.insert("end", "\nIniciando validação e análise local...\n")
        threading.Thread(target=self._worker, daemon=True).start()

    def _worker(self):
        try:
            report = run_builder(Path(self.iso.get()), Path(self.output.get()),
                                 Path(self.sdk.get()) if self.sdk.get() else None,
                                 self.load_base.get(), self.generate_aot.get())
            status = report["build_status"]
            text = (f"\nStatus: {status}\n"
                    f"DISC_ID: {report['game']['disc_id']}\n"
                    f"Relatório: {Path(self.output.get()) / 'ben10-builder-report.json'}\n")
            if report.get("aot_codegen"):
                aot = report["aot_codegen"]
                text += (f"AOT: {aot.get('unique_emitted_instructions')} instruções; "
                         f"{aot.get('translation_units')} unidades; "
                         f"{aot.get('import_wrappers')} wrappers de importação.\n")
            text += "\nAinda bloqueado: .3dsx/.cia jogável requer runtime específico Ben 10.\n"
            self.after(0, lambda: self.log.insert("end", text))
            self.after(0, lambda: messagebox.showinfo("Preparação concluída", status))
        except Exception as exc:
            self.after(0, lambda: self.log.insert("end", f"\nERRO: {exc}\n"))
            self.after(0, lambda: messagebox.showerror("Falha no Builder", str(exc)))
        finally:
            self.after(0, lambda: self.run_button.configure(state="normal"))

if __name__ == "__main__":
    BuilderApp().mainloop()
