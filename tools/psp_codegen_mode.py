"""Production AOT code-generation options and auditable numeric metadata."""
from pathlib import Path
import re

TRANSFER_RECORD = re.compile(rb'\brt\s*\.\s*record_transfer\s*\(')
UNIT = re.compile(r"generated_unit_[0-9]+\.cpp")

def codegen_options(revision, keep_transfer_records=False):
    return ["--no-transfer-records"] if revision >= 37 and not keep_transfer_records else []

def audit_generated(generated, no_transfer_records):
    """Only counts and sizes; never expose the generated guest source."""
    units = 0
    size = 0
    records = 0
    for p in Path(generated).glob("generated_unit_*.cpp"):
        if not UNIT.fullmatch(p.name):
            continue
        data = p.read_bytes()
        units += 1
        size += len(data)
        records += sum(1 for _ in TRANSFER_RECORD.finditer(data))
    if not units:
        raise ValueError("PSPRecomp emitted no generated translation units")
    if no_transfer_records and records:
        raise ValueError("Production AOT still emits transfer diagnostics; check PSPRecomp version")
    return {"translation_units": units, "generated_cpp_bytes": size,
            "transfer_record_calls": records, "transfer_recording_omitted": no_transfer_records}
