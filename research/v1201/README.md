# Multiword source map (V1201)
Re-read original FileInfo and independent record hash, check exact original
instruction positions and widths, reject relocated specialized words (but
do not specialize or replace dynamic/relocated operand data). Use V1195
bounded hash tables and V1196 actual original FileInfo identity catalog.
No original asset bytes or generated mappings are distributed.
