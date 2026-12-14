"""Generate the deterministic one-file fixture for the C++ indexed-disc test."""
import sys
from pathlib import Path
from test_psp_iso_plan import record, SECTOR
from psp_resource_pack import build_pack
def main(root):
    root=Path(root);root.mkdir(parents=True,exist_ok=True)
    data=bytearray(50*SECTOR); p=16*SECTOR
    data[p:p+7]=b"\x01CD001\x01"
    r=record(20,SECTOR,b"\0",2);data[p+156:p+156+len(r)]=r
    r=record(21,SECTOR,b"PSP_GAME",2);data[20*SECTOR:20*SECTOR+len(r)]=r
    r=record(30,5,b"TEST;1");data[21*SECTOR:21*SECTOR+len(r)]=r
    data[30*SECTOR:30*SECTOR+5]=b"hello"
    iso=root/"test.iso";iso.write_bytes(data);build_pack(iso,root/"resources",loose=True)
if __name__=="__main__":
    main(sys.argv[1])
