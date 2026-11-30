#!/usr/bin/env python3
"""Bounded ISO-9660 reader for PSP UMD images (2048-byte sectors)."""
from __future__ import annotations
from dataclasses import dataclass
from pathlib import Path
import re

SECTOR = 2048

class IsoError(ValueError):
    pass

@dataclass(frozen=True)
class Entry:
    name: str
    path: str
    extent: int
    size: int
    is_dir: bool

class Iso9660:
    def __init__(self, image: Path):
        self.image = Path(image)
        self.size = self.image.stat().st_size
        if self.size < 18 * SECTOR or self.size % SECTOR:
            raise IsoError("A imagem não parece um ISO de setores de 2048 bytes.")
        self._file = self.image.open("rb")
        self.volume_space = 0
        self.root = None
        self._read_descriptors()

    def close(self):
        self._file.close()

    def _read(self, offset: int, size: int) -> bytes:
        if offset < 0 or size < 0 or offset + size > self.size:
            raise IsoError("Registro ISO aponta para fora do arquivo.")
        self._file.seek(offset)
        data = self._file.read(size)
        if len(data) != size:
            raise IsoError("Leitura truncada do ISO.")
        return data

    def _read_descriptors(self):
        found = False
        for sector in range(16, min(80, self.size // SECTOR)):
            d = self._read(sector * SECTOR, SECTOR)
            if d[1:6] != b"CD001":
                if found:
                    break
                continue
            if d[0] == 255:
                break
            if d[0] == 1:
                self.volume_space = int.from_bytes(d[80:84], "little")
                if int.from_bytes(d[84:88], "big") != self.volume_space:
                    raise IsoError("Tamanho do volume ISO inconsistente.")
                if int.from_bytes(d[128:130], "little") != SECTOR or int.from_bytes(d[130:132], "big") != SECTOR:
                    raise IsoError("O ISO não usa blocos lógicos de 2048 bytes.")
                rec = self._record(d[156:190], "")
                if not rec or not rec.is_dir:
                    raise IsoError("Diretório raiz inválido no descritor ISO.")
                self.root = rec
                found = True
        if not found or not self.root:
            raise IsoError("Descritor primário ISO-9660 (PVD) não encontrado.")
        if self.volume_space * SECTOR > self.size:
            raise IsoError("Volume declarado é maior que a imagem.")

    @staticmethod
    def _record(data: bytes, parent: str):
        if len(data) < 34 or data[0] < 34 or data[0] > len(data):
            return None
        n = data[32]
        if 33 + n > data[0]:
            raise IsoError("Nome de registro ISO inválido.")
        extent_le = int.from_bytes(data[2:6], "little")
        extent_be = int.from_bytes(data[6:10], "big")
        size_le = int.from_bytes(data[10:14], "little")
        size_be = int.from_bytes(data[14:18], "big")
        if extent_le != extent_be or size_le != size_be:
            raise IsoError("Campos endian duplos inconsistentes.")
        if data[26] or data[27]:
            raise IsoError("Arquivos ISO intercalados não são suportados com segurança.")
        if data[25] & 0x80:
            raise IsoError("Entrada ISO multi-extent ainda não é suportada.")
        ident = data[33:33+n]
        if ident == b"\x00":
            name = ""
        elif ident == b"\x01":
            name = ".."
        else:
            name = ident.decode("ascii", "replace")
            name = name.split(";", 1)[0].rstrip(".")
        path = "/".join(x for x in (parent, name) if x)
        return Entry(name, path, extent_le, size_le, bool(data[25] & 2))

    def list_dir(self, directory: Entry):
        if not directory.is_dir:
            raise IsoError("Tentativa de listar um arquivo como diretório.")
        raw = self._read(directory.extent * SECTOR, directory.size)
        pos = 0
        while pos < len(raw):
            length = raw[pos]
            if length == 0:
                pos = ((pos // SECTOR) + 1) * SECTOR
                continue
            if pos + length > len(raw):
                raise IsoError("Registro de diretório ultrapassa o bloco.")
            rec = self._record(raw[pos:pos+length], directory.path)
            pos += length
            if rec and rec.name not in ("", ".", ".."):
                if rec.extent * SECTOR + rec.size > self.size:
                    raise IsoError(f"Entrada fora da imagem: {rec.path}")
                yield rec

    def walk(self):
        stack = [self.root]
        visited = set()
        while stack:
            directory = stack.pop()
            key = (directory.extent, directory.size)
            if key in visited:
                continue
            visited.add(key)
            children = list(self.list_dir(directory))
            for entry in children:
                yield entry
                if entry.is_dir:
                    stack.append(entry)

    def extract(self, destination: Path):
        destination = Path(destination).resolve()
        destination.mkdir(parents=True, exist_ok=True)
        extracted = []
        for entry in self.walk():
            parts = entry.path.split("/")
            if any(p in ("", ".", "..") or re.search(r'[<>:"|?*]', p) for p in parts):
                raise IsoError(f"Caminho inseguro no ISO: {entry.path}")
            target = (destination.joinpath(*parts)).resolve()
            if destination not in target.parents:
                raise IsoError(f"Path traversal bloqueado: {entry.path}")
            if entry.is_dir:
                target.mkdir(parents=True, exist_ok=True)
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            with target.open("wb") as out:
                remaining = entry.size
                offset = entry.extent * SECTOR
                while remaining:
                    chunk = self._read(offset, min(1024 * 1024, remaining))
                    out.write(chunk)
                    offset += len(chunk)
                    remaining -= len(chunk)
            extracted.append({"path": entry.path, "size": entry.size, "extent": entry.extent})
        return extracted
