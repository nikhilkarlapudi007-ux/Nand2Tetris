# From NAND to Tetris — Building a Computer from First Principles

This repository collects HDL implementations and software tools for Nand2Tetris Projects 1–11. It includes logic gates, arithmetic and memory chips, Hack assembly programs, a C++17 assembler, a C++17 VM translator, Jack analysis/compiler tools, and an original Jack game called **MazeRunner**.

> **Scope and attribution:** The HDL, assembly examples, C++ tools and Jack game in this repository are study/reference implementations assembled for this repository. They are not a claim that every line is the original code submitted for the course. The official Nand2Tetris platform provides the simulators, test scripts and standard Jack OS library; those course files are not redistributed here.

## Repository map

| Project | Topic | Contents |
|---|---|---|
| 1 | Boolean logic | Not, And, Or, Xor, Mux, DMux, 16-bit gates, multi-way muxes/demuxes |
| 2 | Boolean arithmetic | HalfAdder, FullAdder, Add16, Inc16, ALU |
| 3 | Sequential logic | Bit, Register, RAM8, RAM64, RAM512, RAM4K, RAM16K, PC |
| 4 | Machine language | `Mult.asm`, `Fill.asm` |
| 5 | Computer architecture | Memory, CPU, Computer |
| 6 | Assembler | Two-pass Hack assembler in C++17 |
| 7 | VM translator I | Arithmetic, comparison and memory-access commands |
| 8 | VM translator II | Branching, functions, calls/returns, static scope and bootstrap |
| 9 | Jack application | MazeRunner: maze navigation, crystals, pursuing sentry, lives and exit condition |
| 10 | Compiler I | Jack tokenizer and recursive-descent XML syntax analyzer |
| 11 | Compiler II | Jack-to-VM compiler with symbol tables and control-flow generation |

## Build the C++ tools

Requires a C++17 compiler (for example, `g++`). From the repository root:

```bash
make
```

Executables are created in `bin/`:

```bash
bin/assembler projects/04/Mult.asm build/Mult.hack
bin/vmtranslator tests/BasicArithmetic.vm build/BasicArithmetic.asm
bin/jackanalyzer projects/09/MazeRunner/Main.jack
bin/jackcompiler projects/09/MazeRunner/Main.jack
```

The VM translator accepts one `.vm` file or a directory containing `.vm` files. Add `--bootstrap` to initialise `SP=256` and call `Sys.init`.

## Run MazeRunner

1. Open `projects/09/MazeRunner/` with the official Jack Compiler and compile `Main.jack`.
2. Open the generated VM program in the VM Emulator, with the standard Jack OS available.
3. Run it and use the arrow keys to move. Collect all nine crystals, then reach the exit. Avoid the sentry; three collisions end the run.

## Smoke tests

```bash
make test
```

This compiles all C++ tools, assembles both Project 4 programs, translates an authored VM fixture, and checks that MazeRunner passes the Jack analyzer/compiler and that the generated VM can be translated and assembled. This is a **smoke test**, not a substitute for the official Nand2Tetris test suite or a visual run in the Hardware/CPU/VM Emulator.

## Important implementation notes

- Project 6 uses explicit Hack symbol, `comp`, `dest` and `jump` tables and a two-pass label/variable-resolution process.
- Projects 7–8 share one VM translator; the same program handles the smaller Project 7 command set and the complete Project 8 control-flow/function set.
- Projects 10–11 share the same Jack lexical model but are separate executables: one emits an XML parse tree and one emits VM code.
- The Jack compiler covers the standard Jack grammar and common language constructs. Validate it against the supplied official test directories before treating it as a production compiler.
- HDL chips depend on primitive chips and standard hardware components supplied by the course simulator.

## Learning order

Read each project README, open one source file, then run the related simulator tests. The code is intentionally direct and explicit rather than compressed into clever abstractions.
