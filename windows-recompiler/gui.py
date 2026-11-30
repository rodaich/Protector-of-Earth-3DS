#!/usr/bin/env python3
"""Tk GUI for ISO inspection and repository-sample asset reconstruction."""
from pathlib import Path
import threading
import tkinter as tk
from tkinter import filedialog, messagebox, ttk

from pipeline import run_pipeline
from tools.rebuild_repository_samples import run_repository_samples

REPOSITORY_ROOT = Path(__file__).resolve().parents[1]


class App(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Ben 10 3DS Recompiler")
        self.geometry("760x500")
        self.iso = tk.StringVar()
        self.out = tk.StringVar(value=str(Path.cwd() / "Ben10_Recompiler_Output"))
        root = ttk.Frame(self, padding=16)
        root.pack(fill="both", expand=True)
        ttk.Label(root, text="Ben 10: Protector of Earth | Recompiler",
                  font=("Segoe UI", 16, "bold")).pack(anchor="w")
        ttk.Label(root, text="Análise da ISO PSP ou reconstrução das amostras já no GitHub").pack(
            anchor="w", pady=(0, 14))
        self._path_row(root, "ISO PSP:", self.iso, self.pick_iso)
        self._path_row(root, "Pasta de saída:", self.out, self.pick_out)
        actions = ttk.Frame(root)
        actions.pack(anchor="w", pady=12)
        self.run = ttk.Button(actions, text="Analisar ISO", command=self.start_iso)
        self.run.pack(side="left", padx=(0, 8))
        self.run_samples = ttk.Button(
            actions, text="Usar arquivos do repositório", command=self.start_samples)
        self.run_samples.pack(side="left")
        self.log = tk.Text(root, height=15, wrap="word")
        self.log.pack(fill="both", expand=True)
        self.log.insert("end", f"Amostras locais do projeto: {REPOSITORY_ROOT}\n")
        self.log.insert("end", "Você pode reconstruir os recursos versionados sem selecionar ISO.\n")
        self.log.insert("end", "A saída ainda não é um jogo 3DS jogável nem um CIA final.\n")

    def _path_row(self, parent, label, var, command):
        row = ttk.Frame(parent)
        row.pack(fill="x", pady=5)
        ttk.Label(row, text=label, width=16).pack(side="left")
        ttk.Entry(row, textvariable=var).pack(side="left", fill="x", expand=True, padx=6)
        ttk.Button(row, text="Procurar...", command=command).pack(side="left")

    def pick_iso(self):
        path = filedialog.askopenfilename(
            filetypes=[("PSP ISO", "*.iso *.ISO"), ("Todos", "*.*")])
        if path:
            self.iso.set(path)

    def pick_out(self):
        path = filedialog.askdirectory()
        if path:
            self.out.set(path)

    def _set_running(self, running):
        state = "disabled" if running else "normal"
        self.run.configure(state=state)
        self.run_samples.configure(state=state)

    def start_iso(self):
        if not self.iso.get():
            messagebox.showwarning("ISO necessária", "Selecione a ISO ou use a opção de arquivos do repositório.")
            return
        self._set_running(True)
        output = Path(self.out.get())
        self.log.insert("end", "Iniciando leitura da ISO...\n")
        threading.Thread(target=self.worker_iso,
                         args=(Path(self.iso.get()), output), daemon=True).start()

    def start_samples(self):
        self._set_running(True)
        output = Path(self.out.get()) / "Repository_Samples"
        self.log.insert("end", "Reconstruindo recursos R4M/R4S versionados...\n")
        threading.Thread(target=self.worker_samples, args=(output,), daemon=True).start()

    def worker_iso(self, iso_path, output_path):
        try:
            report = run_pipeline(iso_path, output_path)
            lines = [
                f"Status ISO: {report['pipeline_status']}",
                f"Arquivos extraídos: {report['extracted_file_count']}",
                f"Relatório: {output_path / 'analysis-report.json'}",
            ]
            if report["missing_required"]:
                lines.append("Arquivos obrigatórios ausentes: " + ", ".join(report["missing_required"]))
            lines.append("Build de jogo 3DS: ainda não implementada.")
            self.after(0, lambda: self.log.insert("end", "\n".join(lines) + "\n"))
        except Exception as exc:
            self.after(0, lambda: messagebox.showerror("Falha na análise", str(exc)))
        finally:
            self.after(0, lambda: self._set_running(False))

    def worker_samples(self, output_path):
        try:
            report = run_repository_samples(REPOSITORY_ROOT, output_path)
            lines = ["Reconstrução dos recursos concluída."]
            for item in report["archives"]:
                lines.append(
                    f"{item['file']}: {item['container_status']}; "
                    f"texturas={item.get('texture_records', 0)}; "
                    f"PPMG validados={item.get('ppmg_validated', 0)}; "
                    f"áudios brutos={item.get('audio_payloads_extracted', 0)}"
                )
            lines.append(f"Relatório: {output_path / 'repository-assets-report.json'}")
            lines.append("Topologia, áudio e gameplay ainda não estão validados.")
            self.after(0, lambda: self.log.insert("end", "\n".join(lines) + "\n"))
        except Exception as exc:
            self.after(0, lambda: messagebox.showerror("Falha na reconstrução", str(exc)))
        finally:
            self.after(0, lambda: self._set_running(False))


if __name__ == "__main__":
    App().mainloop()
