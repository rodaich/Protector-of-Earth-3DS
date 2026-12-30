# V1162: direct proof metadata on existing snapshot ranges

V1159 proved exact 1.83 GB redundant source compares but its clean combat
measurement remained 2.8% below baseline. Existing context callback looks
up an interval again for every partition slice even after the owner proved
that range exact. V1162 places proof bit 2 in the existing failed944
storage (bit 1 remains mismatch). No additional range storage or layout
change. Only the paused owner can set proof bits; an audit revocation
clears all proof bits before worker publication. The workers skip exactly
the already-proven range, other ranges still perform the original full
comparison and failed ranges copy original bytes. Flag disabled retains
original selection. Audit and independent actual replay must pass before
isolated A/B; no claim of performance yet.
