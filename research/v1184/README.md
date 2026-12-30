# V1184 — original VM instruction-width inventory

This conservative diagnostic uses the owner's original authenticated boot
jump table and original generated VM unit. It follows only analyzable local
control paths, tracks fixed program-pointer increments, and rejects dynamic
PC changes, calls, indirect dispatch, cycles and unknown targets. A candidate
fixed width denotes all analyzed paths reaching the original next-instruction
label with the same nonnegative pointer increment. It is not a guarantee of
code identity or native side-effect equivalence. Candidate lengths still need
source and live PC corroboration.

External format context (read-only research, no code reused):
- [Family Guy PSP R4S archive parser by barncastle](https://gist.github.com/barncastle/c418ab984e7588f43a453eeb10a038f0)
  documents the original related BIGB metadata/relocation structure.
- [Stratigise](https://github.com/Argonaut-PS1-Reverse/Stratigise) (GPL-2.0)
  is an older Croc 1 ASL assembler/disassembler; it motivates proper
  instruction-boundary and entry-point analysis, but is not a Ben 10 tool.
- [ArgonautReverse](https://github.com/Rartrin/ArgonautReverse) reconstructs
  older Croc 2/HP script structure with entry-point-driven parsing. Its own
  noncommercial terms and different opcode map mean do not transplant its
  implementation. Reference only. In particular the original Ben 10
  register-based packed decode must be derived independently from the
  authentic PSP program, not older stack-language opcode labels.

The current original 14,400-VBlank trace contains 1,517,087 observed VM words.
The source-based conservative analysis identified candidate fixed widths for
163 of 256 opcode numbers and 12 of 15 opcode-66 subtypes, corresponding to
676,878 observed visits (44.62%) of one- or two-word candidates. These are
diagnostic counts, not performance improvements.
