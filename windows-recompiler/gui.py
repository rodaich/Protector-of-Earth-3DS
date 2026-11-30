#!/usr/bin/env python3
"""Tk GUI for the local ISO inspection pipeline."""
from pathlib import Path
import threading, tkinter as tk
from tkinter import filedialog, messagebox, ttk
from pipeline import run_pipeline

class App(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Ben 10 3DS Recompiler")
        self.geometry("760x480")
        self.iso=tk.StringVar(); self.out=tk.StringVar(value=str(Path.cwd()/"Ben10_Recompiler_Output"))
        root=ttk.Frame(self,padding=16); root.pack(fill="both",expand=True)
        ttk.Label(root,text="Ben 10: Protector of Earth | Recompiler",font=("Segoe UI",16,"bold")).pack(anchor="w")
        ttk.Label(root,text="Análise e extração local da ISO original do PSP").pack(anchor="w",pady=(0,14))
        self._path_row(root,"ISO PSP:",self.iso,self.pick_iso)
        self._path_row(root,"Pasta de saída:",self.out,self.pick_out)
        self.run=ttk.Button(root,text="Analisar e extrair",command=self.start); self.run.pack(anchor="w",pady=12)
        self.log=tk.Text(root,height=15,wrap="word"); self.log.pack(fill="both",expand=True)
        self.log.insert("end","Selecione a ISO original. O arquivo será processado localmente.\n")
        self.log.insert("end","Aviso: esta versão valida/extrai o disco, mas ainda não gera um jogo 3DS jogável.\n")

    def _path_row(self,parent,label,var,command):
        row=ttk.Frame(parent); row.pack(fill="x",pady=5)
        ttk.Label(row,text=label,width=16).pack(side="left")
        ttk.Entry(row,textvariable=var).pack(side="left",fill="x",expand=True,padx=6)
        ttk.Button(row,text="Procurar...",command=command).pack(side="left")

    def pick_iso(self):
        p=filedialog.askopenfilename(filetypes=[("PSP ISO/CSO","*.iso *.ISO"),("Todos","*.*")])
        if p:self.iso.set(p)
    def pick_out(self):
        p=filedialog.askdirectory()
        if p:self.out.set(p)
    def start(self):
        if not self.iso.get(): messagebox.showwarning("ISO necessária","Selecione a ISO."); return
        self.run.configure(state="disabled")
        self.log.insert("end","Iniciando leitura...\n")
        threading.Thread(target=self.worker,args=(Path(self.iso.get()),Path(self.out.get())),daemon=True).start()
    def worker(self, iso_path, output_path):
        try:
            r=run_pipeline(iso_path,output_path)
            msg=f"Status: {r['pipeline_status']}\nArquivos extraídos: {r['extracted_file_count']}\nRelatório: {output_path/'analysis-report.json'}\n"
            if r["missing_required"]: msg+="Arquivos obrigatórios ausentes: "+", ".join(r["missing_required"])+"\n"
            msg+="Build de jogo 3DS: ainda não implementada.\n"
            self.after(0,lambda:self.log.insert("end",msg))
        except Exception as e:
            self.after(0,lambda:messagebox.showerror("Falha na análise",str(e)))
        finally:self.after(0,lambda:self.run.configure(state="normal"))

if __name__=="__main__": App().mainloop()
