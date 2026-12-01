#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
namespace fs = std::filesystem;

class VMTranslator {
    ofstream out;
    string fileName, functionName;
    int labelCounter = 0;

    static vector<string> split(const string &line) {
        istringstream stream(line);
        vector<string> words;
        string word;
        while (stream >> word) words.push_back(word);
        return words;
    }
    string unique(const string &prefix) { return prefix + "_" + to_string(labelCounter++); }
    string scoped(const string &label) {
        return functionName.empty() ? fileName + "$" + label : functionName + "$" + label;
    }
    void pushD() { out << "@SP\nA=M\nM=D\n@SP\nM=M+1\n"; }
    void popToD() { out << "@SP\nAM=M-1\nD=M\n"; }
    void pushConstant(int value) { out << "@" << value << "\nD=A\n"; pushD(); }

    void arithmetic(const string &op) {
        if (op == "neg" || op == "not") {
            out << "@SP\nA=M-1\nM=" << (op == "neg" ? "-M" : "!M") << "\n";
            return;
        }
        if (op == "add" || op == "sub" || op == "and" || op == "or") {
            popToD();
            out << "@SP\nA=M-1\nM=" << (op == "add" ? "D+M" : op == "sub" ? "M-D" : op == "and" ? "D&M" : "D|M") << "\n";
            return;
        }
        if (op == "eq" || op == "gt" || op == "lt") {
            string yes = unique("CMP_TRUE"), end = unique("CMP_END");
            popToD();
            out << "@SP\nA=M-1\nD=M-D\n@" << yes << "\nD;J" << (op == "eq" ? "EQ" : op == "gt" ? "GT" : "LT")
                << "\n@SP\nA=M-1\nM=0\n@" << end << "\n0;JMP\n(" << yes << ")\n@SP\nA=M-1\nM=-1\n(" << end << ")\n";
            return;
        }
        throw runtime_error("Unknown arithmetic command: " + op);
    }

    string segmentBase(const string &segment) {
        if (segment == "local") return "LCL";
        if (segment == "argument") return "ARG";
        if (segment == "this") return "THIS";
        if (segment == "that") return "THAT";
        throw runtime_error("Not a base-pointer segment: " + segment);
    }

    void push(const string &segment, int index) {
        if (segment == "constant") { pushConstant(index); return; }
        if (segment == "static") out << "@" << fileName << "." << index << "\nD=M\n";
        else if (segment == "pointer") out << "@" << (index == 0 ? "THIS" : "THAT") << "\nD=M\n";
        else if (segment == "temp") out << "@" << (5 + index) << "\nD=M\n";
        else {
            out << "@" << segmentBase(segment) << "\nD=M\n@" << index << "\nA=D+A\nD=M\n";
        }
        pushD();
    }

    void pop(const string &segment, int index) {
        if (segment == "constant") throw runtime_error("Cannot pop to constant");
        if (segment == "static") { popToD(); out << "@" << fileName << "." << index << "\nM=D\n"; return; }
        if (segment == "pointer") { popToD(); out << "@" << (index == 0 ? "THIS" : "THAT") << "\nM=D\n"; return; }
        if (segment == "temp") { popToD(); out << "@" << (5 + index) << "\nM=D\n"; return; }
        out << "@" << segmentBase(segment) << "\nD=M\n@" << index << "\nD=D+A\n@R13\nM=D\n";
        popToD();
        out << "@R13\nA=M\nM=D\n";
    }

    void writeCall(const string &name, int args) {
        string ret = unique("RET");
        out << "@" << ret << "\nD=A\n"; pushD();
        for (const string segment : {"LCL", "ARG", "THIS", "THAT"}) {
            out << "@" << segment << "\nD=M\n"; pushD();
        }
        out << "@SP\nD=M\n@" << (args + 5) << "\nD=D-A\n@ARG\nM=D\n"
            << "@SP\nD=M\n@LCL\nM=D\n@" << name << "\n0;JMP\n(" << ret << ")\n";
    }

    void writeReturn() {
        out << "@LCL\nD=M\n@R13\nM=D\n@5\nA=D-A\nD=M\n@R14\nM=D\n";
        popToD();
        out << "@ARG\nA=M\nM=D\n@ARG\nD=M+1\n@SP\nM=D\n";
        for (const string segment : {"THAT", "THIS", "ARG", "LCL"}) {
            out << "@R13\nAM=M-1\nD=M\n@" << segment << "\nM=D\n";
        }
        out << "@R14\nA=M\n0;JMP\n";
    }

public:
    explicit VMTranslator(const string &outputPath) : out(outputPath) {
        if (!out) throw runtime_error("Cannot open output file: " + outputPath);
    }
    void setFile(const string &name) { fileName = name; functionName.clear(); }
    void bootstrap() {
        out << "@256\nD=A\n@SP\nM=D\n";
        writeCall("Sys.init", 0);
    }
    void translateLine(const vector<string> &w) {
        if (w.empty()) return;
        const string &cmd = w[0];
        if (cmd == "push" || cmd == "pop") {
            if (w.size() != 3) throw runtime_error("Malformed memory command");
            int index = stoi(w[2]);
            if (index < 0 || ((w[1] == "pointer" && index > 1) || (w[1] == "temp" && index > 7))) throw runtime_error("Segment index out of range");
            if (cmd == "push") push(w[1], index); else pop(w[1], index);
        } else if (cmd == "add" || cmd == "sub" || cmd == "neg" || cmd == "eq" || cmd == "gt" || cmd == "lt" || cmd == "and" || cmd == "or" || cmd == "not") {
            arithmetic(cmd);
        } else if (cmd == "label" && w.size() == 2) {
            out << "(" << scoped(w[1]) << ")\n";
        } else if (cmd == "goto" && w.size() == 2) {
            out << "@" << scoped(w[1]) << "\n0;JMP\n";
        } else if (cmd == "if-goto" && w.size() == 2) {
            popToD(); out << "@" << scoped(w[1]) << "\nD;JNE\n";
        } else if (cmd == "function" && w.size() == 3) {
            functionName = w[1];
            out << "(" << functionName << ")\n";
            int locals = stoi(w[2]);
            if (locals < 0) throw runtime_error("Negative local count");
            for (int i = 0; i < locals; ++i) pushConstant(0);
        } else if (cmd == "call" && w.size() == 3) {
            writeCall(w[1], stoi(w[2]));
        } else if (cmd == "return" && w.size() == 1) {
            writeReturn();
        } else {
            throw runtime_error("Malformed or unsupported command: " + w[0]);
        }
    }
    void translateFile(const fs::path &path) {
        setFile(path.stem().string());
        ifstream input(path);
        if (!input) throw runtime_error("Cannot open VM file: " + path.string());
        string line;
        int lineNumber = 0;
        while (getline(input, line)) {
            ++lineNumber;
            size_t comment = line.find("//");
            if (comment != string::npos) line.erase(comment);
            auto words = split(line);
            if (words.empty()) continue;
            try { translateLine(words); }
            catch (const exception &e) { throw runtime_error(path.string() + ":" + to_string(lineNumber) + ": " + e.what()); }
        }
    }
};

int main(int argc, char **argv) {
    if (argc < 3 || argc > 4) {
        cerr << "Usage: vmtranslator <input.vm|directory> <output.asm> [--bootstrap]\n";
        return 1;
    }
    try {
        VMTranslator translator(argv[2]);
        bool bootstrap = argc == 4 && string(argv[3]) == "--bootstrap";
        if (bootstrap) translator.bootstrap();
        fs::path input(argv[1]);
        if (fs::is_directory(input)) {
            vector<fs::path> files;
            for (const auto &entry : fs::directory_iterator(input))
                if (entry.is_regular_file() && entry.path().extension() == ".vm") files.push_back(entry.path());
            sort(files.begin(), files.end());
            for (const auto &file : files) translator.translateFile(file);
        } else {
            translator.translateFile(input);
        }
        cout << "VM translation completed.\n";
    } catch (const exception &e) {
        cerr << "VM translation error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}