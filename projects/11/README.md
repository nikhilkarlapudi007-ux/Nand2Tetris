# Project 11 — Jack compiler

`JackCompiler.cpp` tokenizes Jack, maintains class and subroutine symbol tables, parses statements and expressions, and emits VM code for constructors, methods, functions, arrays, strings, control flow and standard arithmetic operations.

Build from the repository root with `make`:

```bash
bin/jackcompiler projects/09/MazeRunner/Main.jack
```

The generated VM file is placed beside the source. This is a readable study implementation; test it against all official Project 11 programs before relying on it for edge cases.
