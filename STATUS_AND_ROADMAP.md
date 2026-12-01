# Repository Status

**Projects 1–11 have been populated in this repository.** Project 12 (the Jack operating-system library) is intentionally excluded, as requested.

## What is included

- Projects 1–3: combinational logic, arithmetic, registers, RAM hierarchy and program counter HDL.
- Project 4: Hack assembly multiplication and keyboard-controlled screen fill programs.
- Project 5: Memory, CPU and Computer HDL integration.
- Project 6: C++17 two-pass Hack assembler.
- Projects 7–8: C++17 VM translator covering arithmetic, memory segments, labels, branching, functions, calls, returns and optional bootstrap.
- Project 9: original Jack game, **MazeRunner**.
- Project 10: C++17 Jack tokenizer and XML syntax analyzer.
- Project 11: C++17 Jack-to-VM compiler.
- Root Makefile, smoke-test fixture, project guides, and validation notes.

## Validation status

Local smoke tests passed on 2026-12-02: C++17 compilation, assembling both Project 4 programs, translating a VM fixture, parsing and compiling MazeRunner, translating its generated VM, and assembling the generated Hack code.

This is not equivalent to passing all official course test suites. Projects 1–5 have not yet been simulated in the official Hardware Simulator, and the compiler/translator have not been exhaustively checked against every official test. MazeRunner has not yet been visually play-tested in the official VM Emulator.

## Attribution and next steps

The repository contains clear study/reference implementations; it does not claim every file is a verbatim copy of the original course submissions. Learn each implementation, run the official test suites, and refine any differences you find.

Suggested repository name: `nand2tetris-computer-from-first-principles`. Rename manually under GitHub Settings → General → Repository name.
