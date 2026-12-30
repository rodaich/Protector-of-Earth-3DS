# Source plan with exact original terminal handoff (V1217)
Extend the V1200 actual fixed-width closed script runs by one original
successor when that next instruction is not a closed CFG candidate.
Require the same verified original source record and actual successor
PC observation. A width-zero terminal means no presumed instruction
length or behavior: original handler owns all control flow/operand
reading. In the actual original trace the bounded 256 selected blocks
cover 649 distinct guest PCs/461,899 observed visits; 211 terminal PCs
represent 164,373 visits. Upper bound only, no native result.
