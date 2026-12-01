# Project 10 — Jack tokenizer and syntax analyzer

`JackAnalyzer.cpp` tokenizes Jack source, strips line and block comments, escapes XML-sensitive symbols and recursively parses the Jack grammar to write an XML parse tree beside each source file.

Build from the repository root with `make`:

```bash
bin/jackanalyzer projects/09/MazeRunner/Main.jack
```

Use the official JackAnalyzer test suite for full compatibility testing.
