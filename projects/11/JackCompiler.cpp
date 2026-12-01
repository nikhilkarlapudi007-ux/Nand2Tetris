#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;
namespace fs = std::filesystem;

struct Token { string value, type; };
static const vector<string> keywords = {"class","constructor","function","method","field","static","var","int","char","boolean","void","true","false","null","this","let","do","if","else","while","return"};
static const string symbols = "{}()[].,;+-*/&|<>=~";

static vector<Token> tokenize(const string &source) {
    vector<Token> tokens;
    size_t i = 0;
    while (i < source.size()) {
        if (isspace(static_cast<unsigned char>(source[i]))) { ++i; continue; }
        if (source.compare(i, 2, "//") == 0) { i = source.find('\n', i); if (i == string::npos) break; continue; }
        if (source.compare(i, 2, "/*") == 0) { size_t end = source.find("*/", i + 2); if (end == string::npos) throw runtime_error("Unterminated block comment"); i = end + 2; continue; }
        if (source[i] == '"') {
            size_t start = ++i;
            while (i < source.size() && source[i] != '"') ++i;
            if (i == source.size()) throw runtime_error("Unterminated string constant");
            tokens.push_back({source.substr(start, i - start), "string"}); ++i; continue;
        }
        if (symbols.find(source[i]) != string::npos) { tokens.push_back({string(1, source[i]), "symbol"}); ++i; continue; }
        if (isdigit(static_cast<unsigned char>(source[i]))) {
            size_t start = i; while (i < source.size() && isdigit(static_cast<unsigned char>(source[i]))) ++i;
            string value = source.substr(start, i - start);
            int number = stoi(value); if (number > 32767) throw runtime_error("Integer constant exceeds 32767");
            tokens.push_back({value, "integer"}); continue;
        }
        if (isalnum(static_cast<unsigned char>(source[i])) || source[i] == '_') {
            size_t start = i; while (i < source.size() && (isalnum(static_cast<unsigned char>(source[i])) || source[i] == '_')) ++i;
            string value = source.substr(start, i - start);
            bool isKeyword = false; for (const auto &kw : keywords) if (kw == value) isKeyword = true;
            tokens.push_back({value, isKeyword ? "keyword" : "identifier"}); continue;
        }
        throw runtime_error(string("Unexpected character: ") + source[i]);
    }
    return tokens;
}

class Compiler {
    vector<Token> t; size_t p = 0; ofstream out;
    string className, currentFunction, subroutineType;
    enum Kind { STATIC, FIELD, ARG, VAR, NONE };
    struct Symbol { string type; Kind kind; int index; };
    map<string, Symbol> classSymbols, subSymbols;
    int counts[4] = {0,0,0,0}; int labelCount = 0;

    const Token &peek(int offset = 0) const { if (p + offset >= t.size()) throw runtime_error("Unexpected end of Jack source"); return t[p + offset]; }
    bool is(const string &value) const { return p < t.size() && t[p].value == value; }
    string take() { string value = peek().value; ++p; return value; }
    string expect(const string &value) { if (!is(value)) throw runtime_error("Expected '" + value + "', found '" + peek().value + "'"); return take(); }
    int count(Kind k) const { return counts[static_cast<int>(k)]; }
    void define(const string &name, const string &type, Kind k) {
        auto &table = (k == STATIC || k == FIELD) ? classSymbols : subSymbols;
        if (table.count(name)) throw runtime_error("Duplicate variable declaration: " + name);
        table[name] = {type, k, counts[static_cast<int>(k)]++};
    }
    Symbol lookup(const string &name) {
        if (subSymbols.count(name)) return subSymbols.at(name);
        if (classSymbols.count(name)) return classSymbols.at(name);
        throw runtime_error("Undefined variable: " + name);
    }
    string segment(Kind k) {
        if (k == STATIC) return "static";
        if (k == FIELD) return "this";
        if (k == ARG) return "argument";
        if (k == VAR) return "local";
        throw runtime_error("Invalid symbol kind");
    }
    void pushSymbol(const string &name) { Symbol s = lookup(name); out << "push " << segment(s.kind) << " " << s.index << "\n"; }
    void popSymbol(const string &name) { Symbol s = lookup(name); out << "pop " << segment(s.kind) << " " << s.index << "\n"; }
    string newLabel(const string &prefix) { return prefix + "_" + to_string(labelCount++); }
    void compileType(bool allowVoid = false) {
        if (is("int") || is("char") || is("boolean") || (allowVoid && is("void"))) { take(); return; }
        if (peek().type == "identifier") { take(); return; }
        throw runtime_error("Expected a type, found '" + peek().value + "'");
    }
    void compileClassVarDec() {
        Kind k = take() == "static" ? STATIC : FIELD;
        compileType();
        string declaredType = t[p - 1].value;
        define(take(), declaredType, k);
        while (is(",")) { take(); define(take(), declaredType, k); }
        expect(";");
    }
    void compileParameterList() {
        if (is(")")) return;
        while (true) {
            compileType(); string type = t[p-1].value;
            string name = take(); define(name, type, ARG);
            if (!is(",")) break;
            take();
        }
    }
    void compileVarDec() {
        expect("var"); compileType(); string type = t[p-1].value;
        define(take(), type, VAR);
        while (is(",")) { take(); define(take(), type, VAR); }
        expect(";");
    }
    void compileStatements() {
        while (is("let") || is("if") || is("while") || is("do") || is("return")) {
            if (is("let")) compileLet(); else if (is("if")) compileIf(); else if (is("while")) compileWhile(); else if (is("do")) compileDo(); else compileReturn();
        }
    }
    void compileLet() {
        expect("let"); string name = take(); bool array = false;
        if (is("[")) { array = true; take(); pushSymbol(name); compileExpression(); expect("]"); out << "add\n"; }
        expect("="); compileExpression(); expect(";");
        if (array) out << "pop temp 0\npop pointer 1\npush temp 0\npop that 0\n";
        else popSymbol(name);
    }
    void compileIf() {
        expect("if"); string yes = newLabel("IF_TRUE"), no = newLabel("IF_FALSE"), end = newLabel("IF_END");
        expect("("); compileExpression(); expect(")"); out << "if-goto " << yes << "\ngoto " << no << "\nlabel " << yes << "\n";
        expect("{"); compileStatements(); expect("}");
        if (is("else")) { out << "goto " << end << "\nlabel " << no << "\n"; take(); expect("{"); compileStatements(); expect("}"); out << "label " << end << "\n"; }
        else out << "label " << no << "\n";
    }
    void compileWhile() {
        expect("while"); string exp = newLabel("WHILE_EXP"), end = newLabel("WHILE_END");
        out << "label " << exp << "\n"; expect("("); compileExpression(); expect(")"); out << "not\nif-goto " << end << "\n";
        expect("{"); compileStatements(); expect("}"); out << "goto " << exp << "\nlabel " << end << "\n";
    }
    void compileDo() { expect("do"); compileSubroutineCall(); expect(";"); out << "pop temp 0\n"; }
    void compileReturn() {
        expect("return"); if (is(";")) out << "push constant 0\n"; else compileExpression();
        expect(";"); out << "return\n";
    }
    void compileExpression() {
        compileTerm();
        while (is("+") || is("-") || is("*") || is("/") || is("&") || is("|") || is("<") || is(">") || is("=")) {
            string op = take(); compileTerm();
            if (op == "+") out << "add\n"; else if (op == "-") out << "sub\n";
            else if (op == "*") out << "call Math.multiply 2\n"; else if (op == "/") out << "call Math.divide 2\n";
            else if (op == "&") out << "and\n"; else if (op == "|") out << "or\n";
            else if (op == "<") out << "lt\n"; else if (op == ">") out << "gt\n"; else out << "eq\n";
        }
    }
    void compileTerm() {
        Token token = peek();
        if (token.type == "integer") { take(); out << "push constant " << token.value << "\n"; return; }
        if (token.type == "string") {
            take(); out << "push constant " << token.value.size() << "\ncall String.new 1\n";
            for (unsigned char ch : token.value) out << "push constant " << static_cast<int>(ch) << "\ncall String.appendChar 2\n";
            return;
        }
        if (token.value == "true") { take(); out << "push constant 0\nnot\n"; return; }
        if (token.value == "false" || token.value == "null") { take(); out << "push constant 0\n"; return; }
        if (token.value == "this") { take(); out << "push pointer 0\n"; return; }
        if (token.value == "(") { take(); compileExpression(); expect(")"); return; }
        if (token.value == "-" || token.value == "~") { string op = take(); compileTerm(); out << (op == "-" ? "neg\n" : "not\n"); return; }
        if (token.type == "identifier") {
            string name = take();
            if (is("[")) { take(); pushSymbol(name); compileExpression(); expect("]"); out << "add\npop pointer 1\npush that 0\n"; return; }
            if (is("(") || is(".")) { --p; compileSubroutineCall(); return; }
            pushSymbol(name); return;
        }
        throw runtime_error("Invalid term starting with '" + token.value + "'");
    }
    int compileExpressionList() {
        int count = 0;
        if (is(")")) return count;
        while (true) { compileExpression(); ++count; if (!is(",")) break; take(); }
        return count;
    }
    void compileSubroutineCall() {
        string first = take(), target; int args = 0;
        if (is(".")) {
            take(); string second = take();
            if (subSymbols.count(first) || classSymbols.count(first)) {
                pushSymbol(first); target = lookup(first).type + "." + second; args = 1;
            } else target = first + "." + second;
        } else {
            target = className + "." + first;
            if (subroutineType == "method") { out << "push pointer 0\n"; args = 1; }
        }
        expect("("); args += compileExpressionList(); expect(")");
        out << "call " << target << " " << args << "\n";
    }
    void compileSubroutine() {
        subroutineType = take(); bool constructor = subroutineType == "constructor";
        if (!is("void")) compileType(); else take();
        string name = take(); currentFunction = className + "." + name;
        subSymbols.clear(); counts[static_cast<int>(ARG)] = 0; counts[static_cast<int>(VAR)] = 0;
        if (subroutineType == "method") define("this", className, ARG);
        expect("("); compileParameterList(); expect(")"); expect("{");
        while (is("var")) compileVarDec();
        out << "function " << currentFunction << " " << count(VAR) << "\n";
        if (constructor) out << "push constant " << count(FIELD) << "\ncall Memory.alloc 1\npop pointer 0\n";
        else if (subroutineType == "method") out << "push argument 0\npop pointer 0\n";
        compileStatements(); expect("}");
    }

public:
    Compiler(vector<Token> tokens, const string &outputPath) : t(std::move(tokens)), out(outputPath) {
        if (!out) throw runtime_error("Cannot create output VM file: " + outputPath);
    }
    void compile() {
        expect("class"); className = take(); expect("{");
        while (is("static") || is("field")) compileClassVarDec();
        while (is("constructor") || is("function") || is("method")) compileSubroutine();
        expect("}"); if (p != t.size()) throw runtime_error("Unexpected tokens after class definition");
    }
};

static string readFile(const fs::path &path) { ifstream in(path); if (!in) throw runtime_error("Cannot open " + path.string()); return string(istreambuf_iterator<char>(in), {}); }
int main(int argc, char **argv) {
    if (argc != 2) { cerr << "Usage: jackcompiler <file.jack|directory>\n"; return 1; }
    try {
        fs::path input(argv[1]); vector<fs::path> files;
        if (fs::is_directory(input)) { for (const auto &e : fs::directory_iterator(input)) if (e.path().extension() == ".jack") files.push_back(e.path()); }
        else files.push_back(input);
        for (const auto &file : files) {
            auto tokens = tokenize(readFile(file));
            fs::path output = file; output.replace_extension(".vm");
            Compiler compiler(std::move(tokens), output.string());
            compiler.compile(); cout << "Compiled " << file.filename().string() << "\n";
        }
    } catch (const exception &e) { cerr << "Jack compiler error: " << e.what() << "\n"; return 1; }
    return 0;
}