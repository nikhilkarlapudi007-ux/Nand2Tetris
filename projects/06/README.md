# Project 6 — Hack assembler (C++17)

A two-pass assembler for Hack assembly. Pass one records labels; pass two resolves A-instructions, allocates variables starting at RAM[16], and encodes C-instructions.

Build from the repository root with `make`, then run:

```bash
bin/assembler projects/04/Mult.asm build/Mult.hack
```
