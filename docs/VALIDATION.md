# Validation log

## Checks performed locally

- `g++ -std=c++17 -Wall -Wextra -Wpedantic -O2` builds the assembler, VM translator, Jack analyzer and Jack compiler without compiler warnings.
- Project 4 `Mult.asm` and `Fill.asm` assemble successfully.
- `tests/BasicArithmetic.vm` translates successfully.
- `projects/09/MazeRunner/Main.jack` parses to XML and compiles to VM.
- The generated MazeRunner VM translates to Hack assembly and the Hack assembler produces a `.hack` output.

## Not yet verified

- HDL simulation for Projects 1–5.
- Exact byte-for-byte comparisons against all official assembler, VM translator, Jack Analyzer and Jack Compiler test outputs.
- Visual gameplay and keyboard timing in the VM Emulator.

Use the official Nand2Tetris software suite and test directories for these checks. Do not treat a successful C++ build as proof that a translator/compiler passes every language edge case.
