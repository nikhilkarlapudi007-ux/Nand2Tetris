CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
BIN := bin

.PHONY: all clean test
all: $(BIN)/assembler $(BIN)/vmtranslator $(BIN)/jackanalyzer $(BIN)/jackcompiler

$(BIN):
	mkdir -p $(BIN)

$(BIN)/assembler: projects/06/Assembler.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BIN)/vmtranslator: projects/07/VMTranslator.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BIN)/jackanalyzer: projects/10/JackAnalyzer.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BIN)/jackcompiler: projects/11/JackCompiler.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

test: all
	mkdir -p build/maze-runner
	cp projects/09/MazeRunner/Main.jack build/maze-runner/
	$(BIN)/assembler projects/04/Mult.asm build/Mult.hack
	$(BIN)/assembler projects/04/Fill.asm build/Fill.hack
	$(BIN)/vmtranslator tests/BasicArithmetic.vm build/BasicArithmetic.asm
	$(BIN)/jackanalyzer build/maze-runner/Main.jack
	$(BIN)/jackcompiler build/maze-runner/Main.jack
	$(BIN)/vmtranslator build/maze-runner/Main.vm build/maze-runner/Main.asm
	$(BIN)/assembler build/maze-runner/Main.asm build/maze-runner/Main.hack
	@echo "Smoke tests passed. Run the official Nand2Tetris Hardware/CPU/VM/Jack test suites for full validation."

clean:
	rm -rf $(BIN) build
