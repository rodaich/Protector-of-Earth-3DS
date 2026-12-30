# V1194 — owner-local bounded native block metadata generation

Choose a limited hot block budget from the verified V1192 source plan;
independently read the owner's original FileInfo and exact record SHA,
require exact original selected words and bounded record offsets, and
refuse any candidate spanning a relocation site. Emit only private sparse
archive identity/source offset -> native block ID tables. The public
generator includes no original words, archive bytes or game assets.

The V1193 reader/registry host test uses the locally generated map with
synthetic guest bases, checks each exact source offset and rejects
unauthenticated, invalid and stale mappings. Actual original-lifetime
identity must come from the V1190 load-time diagnostic and live original
code/dispatch guards. Native block bodies are not yet emitted or linked
by this component; no gameplay performance claim.
