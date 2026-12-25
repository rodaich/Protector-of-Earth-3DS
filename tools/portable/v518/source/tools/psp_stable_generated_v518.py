"""Keep incremental AOT outputs untouched only when identical.
No skip of generation, source topology checks or compiler flags. Text writers
retain pathlib's original encoding/newline behavior on Windows and Unix.
"""
from pathlib import Path

def stable_text(dst:Path,value:str)->bool:
    try:
        if dst.is_file() and dst.read_text()==value:
            return False
    except (OSError,UnicodeError):
        pass # original writer would replace unreadable/corrupt output
    dst.write_text(value)
    return True

def stable_bytes(dst:Path,value:bytes)->bool:
    try:
        if dst.is_file() and dst.read_bytes()==value:
            return False
    except OSError:
        pass
    dst.write_bytes(value)
    return True
