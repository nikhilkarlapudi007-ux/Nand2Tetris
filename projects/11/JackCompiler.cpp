#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

class JackTokenizer {
public:
    std::vector<std::pair<std::string, std::string>> tokens;
    int pos = -1;
    std::string type;
    std::string token;

    explicit JackTokenizer(const std::string& inputfile) {
        static const std::unordered_set<std::string> keywords = {
            "class", "constructor", "function", "method", "field", "static", "var",
            "int", "char", "boolean", "void", "true", "false", "null", "this",
            "let", "do", "if", "else", "while", "return"
        };
        static const std::string symbols = "{}()[].,;+-*/&|<>=~";

        std::ifstream f(inputfile);
        std::ostringstream ss;
        ss << f.rdbuf();
        std::string text = ss.str();

        size_t i = 0;
        while (i < text.size()) {
            char c = text[i];
            if (i + 1 < text.size() && text[i] == '/' && text[i + 1] == '/') {
                size_t nl = text.find('\n', i);
                if (nl == std::string::npos) break;
                i = nl + 1;
            } else if (i + 1 < text.size() && text[i] == '/' && text[i + 1] == '*') {
                size_t end = text.find("*/", i + 2);
                if (end == std::string::npos) break;
                i = end + 2;
            } else if (std::isspace(static_cast<unsigned char>(c))) {
                i += 1;
            } else if (symbols.find(c) != std::string::npos) {
                tokens.emplace_back("symbol", std::string(1, c));
                i += 1;
            } else if (c == '"') {
                size_t j = text.find('"', i + 1);
                tokens.emplace_back("stringConstant", text.substr(i + 1, j - (i + 1)));
                i = j + 1;
            } else {
                size_t j = i;
                while (j < text.size() && (std::isalnum(static_cast<unsigned char>(text[j])) || text[j] == '_')) {
                    j += 1;
                }
                std::string word = text.substr(i, j - i);
                bool all_digits = !word.empty() && std::all_of(word.begin(), word.end(), [](unsigned char ch) {
                    return std::isdigit(ch);
                });
                if (keywords.count(word)) {
                    tokens.emplace_back("keyword", word);
                } else if (all_digits) {
                    tokens.emplace_back("integerConstant", word);
                } else {
                    tokens.emplace_back("identifier", word);
                }
                i = j;
            }
        }
    }

    bool has_more_tokens() const {
        return pos + 1 < static_cast<int>(tokens.size());
    }

    void advance() {
        pos += 1;
        type = tokens[pos].first;
        token = tokens[pos].second;
    }

    std::pair<std::string, std::string> peek() const {
        if (has_more_tokens()) {
            return tokens[pos + 1];
        }
        return {"", ""};
    }
};

struct VarInfo {
    std::string type;
    std::string kind;
    int idx = -1;
    bool found = false;
};

class CompilationEngine {
public:
    JackTokenizer& tknzer;
    std::ofstream file;
    std::string class_name;
    std::unordered_map<std::string, VarInfo> class_vars;
    std::unordered_map<std::string, VarInfo> sub_vars;
    std::unordered_map<std::string, int> counts;
    int label_count = 0;

    CompilationEngine(JackTokenizer& tokenizer, const std::string& op_path)
        : tknzer(tokenizer), file(op_path) {
        counts = {{"static", 0}, {"this", 0}, {"argument", 0}, {"local", 0}};
        if (tknzer.has_more_tokens()) {
            tknzer.advance();
        }
    }

    std::string process(const std::vector<std::string>& expected = {}) {
        if (!expected.empty() &&
            std::find(expected.begin(), expected.end(), tknzer.token) == expected.end()) {
            throw std::runtime_error("SyntaxError: unexpected token '" + tknzer.token + "'");
        }
        std::string val = tknzer.token;
        if (tknzer.has_more_tokens()) {
            tknzer.advance();
        }
        return val;
    }

    std::string process(const std::string& expected) {
        return process(std::vector<std::string>{expected});
    }

    VarInfo get_var(const std::string& name) const {
        if (sub_vars.count(name)) return sub_vars.at(name);
        if (class_vars.count(name)) return class_vars.at(name);
        return VarInfo{};
    }

    void compile_class() {
        process("class");
        class_name = process();
        process("{");
        while (tknzer.token == "static" || tknzer.token == "field") {
            compile_class_var_dec();
        }
        while (tknzer.token == "constructor" || tknzer.token == "function" || tknzer.token == "method") {
            compile_subroutine_Dec();
        }
        process("}");
    }

    void compile_class_var_dec() {
        std::string kind = process(std::vector<std::string>{"static", "field"});
        if (kind == "field") kind = "this";
        std::string vtype = process();
        std::string vname = process();
        class_vars[vname] = {vtype, kind, counts[kind]++, true};
        while (tknzer.token == ",") {
            process(",");
            vname = process();
            class_vars[vname] = {vtype, kind, counts[kind]++, true};
        }
        process(";");
    }

    void compile_subroutine_Dec() {
        sub_vars.clear();
        counts["argument"] = 0;
        counts["local"] = 0;

        std::string sub_kind = process(std::vector<std::string>{"constructor", "function", "method"});
        if (sub_kind == "method") {
            sub_vars["this"] = {class_name, "argument", 0, true};
            counts["argument"] = 1;
        }

        process(); // return type / void
        std::string sub_name = process();
        process("(");
        compile_parameter_list();
        process(")");

        // compile_subroutine_body
        process("{");
        while (tknzer.token == "var") {
            compile_var_dec();
        }

        file << "function " << class_name << "." << sub_name << " " << counts["local"] << "\n";
        if (sub_kind == "constructor") {
            file << "push constant " << counts["this"] << "\ncall Memory.alloc 1\npop pointer 0\n";
        } else if (sub_kind == "method") {
            file << "push argument 0\npop pointer 0\n";
        }

        compile_statements();
        process("}");
    }

    void compile_parameter_list() {
        if (tknzer.token != ")") {
            std::string vtype = process();
            std::string vname = process();
            sub_vars[vname] = {vtype, "argument", counts["argument"]++, true};
            while (tknzer.token == ",") {
                process(",");
                vtype = process();
                vname = process();
                sub_vars[vname] = {vtype, "argument", counts["argument"]++, true};
            }
        }
    }

    void compile_var_dec() {
        process("var");
        std::string vtype = process();
        std::string vname = process();
        sub_vars[vname] = {vtype, "local", counts["local"]++, true};
        while (tknzer.token == ",") {
            process(",");
            vname = process();
            sub_vars[vname] = {vtype, "local", counts["local"]++, true};
        }
        process(";");
    }

    void compile_statements() {
        while (tknzer.token == "if" || tknzer.token == "let" || tknzer.token == "while" ||
               tknzer.token == "do" || tknzer.token == "return") {
            if (tknzer.token == "if") compile_if();
            else if (tknzer.token == "let") compile_let();
            else if (tknzer.token == "do") compile_do();
            else if (tknzer.token == "return") compile_return();
            else if (tknzer.token == "while") compile_while();
        }
    }

    void compile_if() {
        std::string l1 = "L_" + std::to_string(label_count);
        std::string l2 = "L_" + std::to_string(label_count + 1);
        label_count += 2;

        process("if");
        process("(");
        compile_expression();
        process(")");
        file << "not\nif-goto " << l1 << "\n";
        process("{");
        compile_statements();
        process("}");

        if (tknzer.token == "else") {
            file << "goto " << l2 << "\nlabel " << l1 << "\n";
            process("else");
            process("{");
            compile_statements();
            process("}");
            file << "label " << l2 << "\n";
        } else {
            file << "label " << l1 << "\n";
        }
    }

    void compile_let() {
        process("let");
        std::string vname = process();
        VarInfo info = get_var(vname);
        if (tknzer.token == "[") {
            file << "push " << info.kind << " " << info.idx << "\n";
            process("[");
            compile_expression();
            process("]");
            file << "add\n";
            process("=");
            compile_expression();
            process(";");
            file << "pop temp 0\npop pointer 1\npush temp 0\npop that 0\n";
        } else {
            process("=");
            compile_expression();
            process(";");
            file << "pop " << info.kind << " " << info.idx << "\n";
        }
    }

    void compile_while() {
        std::string l1 = "L_" + std::to_string(label_count);
        std::string l2 = "L_" + std::to_string(label_count + 1);
        label_count += 2;

        file << "label " << l1 << "\n";
        process("while");
        process("(");
        compile_expression();
        process(")");
        file << "not\nif-goto " << l2 << "\n";
        process("{");
        compile_statements();
        process("}");
        file << "goto " << l1 << "\nlabel " << l2 << "\n";
    }

    void compile_do() {
        process("do");
        compile_subroutine_call();
        process(";");
        file << "pop temp 0\n";
    }

    void compile_return() {
        process("return");
        if (tknzer.token != ";") {
            compile_expression();
        } else {
            file << "push constant 0\n";
        }
        process(";");
        file << "return\n";
    }

    void compile_expression() {
        compile_term();
        static const std::unordered_map<std::string, std::string> op_map = {
            {"+", "add\n"}, {"-", "sub\n"}, {"&", "and\n"}, {"|", "or\n"},
            {"<", "lt\n"},  {">", "gt\n"},  {"=", "eq\n"},
            {"*", "call Math.multiply 2\n"}, {"/", "call Math.divide 2\n"}
        };
        while (op_map.count(tknzer.token)) {
            std::string op = process();
            compile_term();
            file << op_map.at(op);
        }
    }

    void compile_term() {
        if (tknzer.type == "integerConstant") {
            std::string val = process();
            file << "push constant " << val << "\n";
        } else if (tknzer.type == "stringConstant") {
            std::string s = process();
            file << "push constant " << std::max<size_t>(s.size(), 1) << "\ncall String.new 1\n";
            for (char c : s) {
                file << "push constant " << static_cast<int>(static_cast<unsigned char>(c))
                     << "\ncall String.appendChar 2\n";
            }
        } else if (tknzer.token == "true" || tknzer.token == "false" ||
                   tknzer.token == "null" || tknzer.token == "this") {
            std::string kw = process();
            if (kw == "true") file << "push constant 1\nneg\n";
            else if (kw == "false" || kw == "null") file << "push constant 0\n";
            else if (kw == "this") file << "push pointer 0\n";
        } else if (tknzer.token == "-" || tknzer.token == "~") {
            std::string uop = process();
            compile_term();
            file << (uop == "-" ? "neg\n" : "not\n");
        } else if (tknzer.token == "(") {
            process("(");
            compile_expression();
            process(")");
        } else if (tknzer.type == "identifier") {
            auto next_tok = tknzer.peek();
            if (next_tok.second == "[") {
                std::string vname = process();
                VarInfo info = get_var(vname);
                file << "push " << info.kind << " " << info.idx << "\n";
                process("[");
                compile_expression();
                process("]");
                file << "add\npop pointer 1\npush that 0\n";
            } else if (next_tok.second == "(" || next_tok.second == ".") {
                compile_subroutine_call();
            } else {
                std::string vname = process();
                VarInfo info = get_var(vname);
                file << "push " << info.kind << " " << info.idx << "\n";
            }
        }
    }

    void compile_subroutine_call() {
        std::string name = process();
        if (tknzer.token == "(") {
            file << "push pointer 0\n";
            process("(");
            int nargs = 1 + compile_expression_list();
            process(")");
            file << "call " << class_name << "." << name << " " << nargs << "\n";
        } else if (tknzer.token == ".") {
            process(".");
            std::string sub_name = process();
            VarInfo info = get_var(name);
            std::string call_target;
            int nargs = 0;
            if (info.found) {
                file << "push " << info.kind << " " << info.idx << "\n";
                call_target = info.type + "." + sub_name;
                nargs = 1;
            } else {
                call_target = name + "." + sub_name;
                nargs = 0;
            }
            process("(");
            nargs += compile_expression_list();
            process(")");
            file << "call " << call_target << " " << nargs << "\n";
        }
    }

    int compile_expression_list() {
        int count = 0;
        if (tknzer.token != ")") {
            compile_expression();
            count = 1;
            while (tknzer.token == ",") {
                process(",");
                compile_expression();
                count += 1;
            }
        }
        return count;
    }

    void close() {
        file.close();
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        return 0;
    }

    std::string input_path = argv[1];
    while (input_path.size() > 1 && input_path.back() == '/') {
        input_path.pop_back();
    }

    std::vector<std::string> jack_files;
    if (fs::is_directory(input_path)) {
        for (const auto& entry : fs::directory_iterator(input_path)) {
            if (entry.path().extension() == ".jack") {
                jack_files.push_back(entry.path().string());
            }
        }
    } else {
        jack_files.push_back(input_path);
    }

    for (const auto& jack_file : jack_files) {
        std::string base = jack_file.substr(0, jack_file.size() - 5);
        JackTokenizer tokenizer(jack_file);
        CompilationEngine engine(tokenizer, base + ".vm");
        engine.compile_class();
        engine.close();
    }

    return 0;
}
