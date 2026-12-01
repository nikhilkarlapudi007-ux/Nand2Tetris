# Project 8 — VM translator II

The Project 7 translator also implements `label`, `goto`, `if-goto`, `function`, `call`, `return`, function-scoped branch labels, static variables and optional bootstrap code.

```bash
make
bin/vmtranslator path/to/Program/ build/Program.asm --bootstrap
```

A directory is translated in sorted filename order. Use the official VM Emulator test suite to validate multi-file programs and call/return behaviour.
