# Shared native suffix DAG (V1216)
Actual expanded source plan contains 252 native source-bound blocks,
700 instruction occurrences. Exact suffix interning reduces this to
362 shared native step nodes (48.29% fewer cloned instructions);
owner-local generated C++ decreases from 2,459,942 to 1,792,707 bytes.
Each node uses its own current live PC-relative successor guard,
original word and table target, original handler control flow, packed
stack store and transfer budget. The next original word is fetched
only after the preceding original handler. Different source blocks can
share an identical suffix without assuming immutable guest state.
Use compact dense authenticated block lookup; require actual V1202
expanded architecture proof, then separate V1216 B/A exact architecture
and original replay before measuring clean O/P.
