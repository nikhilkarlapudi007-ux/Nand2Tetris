# From NAND to Tetris — Computer Construction & Toolchain

A repository for documenting and implementing the Nand2Tetris course sequence (Projects 1–11), with a planned C++17 toolchain and HDL implementations.

## Current status (accurate inventory as of 2026-12-02)

**The repository currently contains only this README.** The C++ assembler, VM translator, Jack compiler, HDL implementations, and Jack application have not yet been committed. An earlier staging note overstated the files present; this README corrects that.

## Roadmap

| Project | Topic | Planned contents | Status |
|---|---|---|---|
| 1 | Boolean Logic | HDL gates (Not, And, Or, Xor, Mux, DMux, multi-bit, etc.) | Not yet added |
| 2 | Boolean Arithmetic | HalfAdder, FullAdder, Adders, ALU | Not yet added |
| 3 | Sequential Logic | Flip-flops, registers, RAM chips, PC | Not yet added |
| 4 | Machine Language | Assembly examples (Mult, Fill) | Not yet added |
| 5 | Computer Architecture | CPU, Memory, Computer HDL | Not yet added |
| 6 | Assembler | C++17 assembler translating .asm to .hack | Not yet added |
| 7 | VM Translator I | C++17 arithmetic and memory-access translation | Not yet added |
| 8 | VM Translator II | Branching, functions, calls, returns, bootstrap | Not yet added |
| 9 | Jack Application | Original Jack app/source and assets from owner | Awaiting user's source; do not fabricate as personal coursework |
| 10 | Compiler I | Jack tokenizer and syntax analyzer / XML parse tree | Not yet added |
| 11 | Compiler II | Jack compiler generating VM code | Not yet added |

## Planned toolchain style

C++ implementations will be adapted from the owner's Python versions, aiming for readable direct translations rather than clever abstractions. Build with `g++ -std=c++17 -Wall -Wextra -Wpedantic -O2` and verify against official tests using the official simulators. Course test files should not be redistributed unless licensing permits.

## Rename suggestion

Suggested repo name: `nand2tetris-computer-from-first-principles`. Rename manually in GitHub Settings → General → Repository name (rename operation unavailable via connected tool).
