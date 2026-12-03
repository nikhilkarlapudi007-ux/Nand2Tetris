#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace fs = std::filesystem;

static std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        start++;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        end--;
    }
    return s.substr(start, end - start);
}

class Parser {
public:
    std::vector<std::vector<std::string>> lines;

    explicit Parser(const std::string& filename) {
        std::ifstream f(filename);
        std::string line;
        while (std::getline(f, line)) {
            size_t comment_pos = line.find("//");
            if (comment_pos != std::string::npos) {
                line = line.substr(0, comment_pos);
            }
            std::string clean_cmd = trim(line);
            if (!clean_cmd.empty()) {
                std::istringstream iss(clean_cmd);
                std::vector<std::string> parts;
                std::string tok;
                while (iss >> tok) {
                    parts.push_back(tok);
                }
                lines.push_back(parts);
            }
        }
    }

    std::string command_type(const std::vector<std::string>& command) const {
        const std::string& cmd = command[0];
        if (cmd == "add" || cmd == "sub" || cmd == "neg" || cmd == "and" ||
            cmd == "or" || cmd == "lt" || cmd == "gt" || cmd == "eq" || cmd == "not") {
            return "C_ARITHMETIC";
        } else if (cmd == "push") {
            return "C_PUSH";
        } else if (cmd == "pop") {
            return "C_POP";
        } else if (cmd == "label" || cmd == "goto" || cmd == "if-goto") {
            return "C_BRANCH";
        } else if (cmd == "function" || cmd == "call" || cmd == "return") {
            return "C_FUNCTION";
        } else {
            return "UNKNOWN";
        }
    }
};

class CodeWriter {
public:
    std::ofstream file;
    std::string filename;
    int label_counter = 0;
    int call_counter = 0;
    std::string current_function = "";

    explicit CodeWriter(const std::string& output) : file(output) {
        filename = fs::path(output).stem().string();
    }

    void write_bootstrap() {
        file << "@256\nD=A\n@SP\nM=D\n";
        call_function("Sys.init", 0);
    }

    void write_arithmetic(const std::vector<std::string>& command) {
        const std::string& cmd = command[0];
        std::string asm_code;

        if (cmd == "add" || cmd == "sub" || cmd == "and" || cmd == "or") {
            asm_code += "@SP\nAM=M-1\nD=M\n@SP\nAM=M-1\n";
            if (cmd == "add") asm_code += "M=D+M\n";
            else if (cmd == "sub") asm_code += "M=M-D\n";
            else if (cmd == "and") asm_code += "M=D&M\n";
            else if (cmd == "or") asm_code += "M=D|M\n";
            asm_code += "@SP\nM=M+1\n";
        } else if (cmd == "neg" || cmd == "not") {
            asm_code += "@SP\nA=M-1\n";
            if (cmd == "not") asm_code += "M=!M\n";
            else if (cmd == "neg") asm_code += "M=-M\n";
        } else if (cmd == "eq" || cmd == "lt" || cmd == "gt") {
            std::string label_true = "TRUE_" + std::to_string(label_counter);
            std::string label_end = "END_" + std::to_string(label_counter);
            label_counter += 1;

            asm_code += "@SP\nAM=M-1\nD=M\n@SP\nAM=M-1\nD=M-D\n";
            if (cmd == "eq") asm_code += "@" + label_true + "\nD;JEQ\n";
            else if (cmd == "lt") asm_code += "@" + label_true + "\nD;JLT\n";
            else if (cmd == "gt") asm_code += "@" + label_true + "\nD;JGT\n";

            asm_code += "@SP\nA=M\nM=0\n@" + label_end + "\n0;JMP\n";
            asm_code += "(" + label_true + ")\n@SP\nA=M\nM=-1\n";
            asm_code += "(" + label_end + ")\n@SP\nM=M+1\n";
        }

        file << asm_code;
    }

    void write_push_pop(const std::vector<std::string>& command) {
        const std::string& cmd = command[0];
        const std::string& segment = command[1];
        int index = std::stoi(command[2]);
        std::string asm_code;

        static const std::unordered_map<std::string, std::string> segment_map = {
            {"local", "LCL"}, {"argument", "ARG"}, {"this", "THIS"}, {"that", "THAT"}
        };

        if (cmd == "push") {
            if (segment_map.count(segment)) {
                asm_code += "@" + segment_map.at(segment) + "\nD=M\n@" + std::to_string(index) +
                            "\nA=D+A\nD=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
            } else if (segment == "pointer") {
                std::string base = (index == 0) ? "THIS" : "THAT";
                asm_code += "@" + base + "\nD=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
            } else if (segment == "constant") {
                asm_code += "@" + std::to_string(index) + "\nD=A\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
            } else if (segment == "temp") {
                asm_code += "@" + std::to_string(5 + index) + "\nD=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
            } else if (segment == "static") {
                asm_code += "@" + filename + "." + std::to_string(index) +
                            "\nD=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
            }
        } else if (cmd == "pop") {
            if (segment_map.count(segment)) {
                asm_code += "@" + segment_map.at(segment) + "\nD=M\n@" + std::to_string(index) +
                            "\nD=D+A\n@R13\nM=D\n";
                asm_code += "@SP\nAM=M-1\nD=M\n@R13\nA=M\nM=D\n";
            } else if (segment == "pointer") {
                std::string base = (index == 0) ? "THIS" : "THAT";
                asm_code += "@SP\nAM=M-1\nD=M\n@" + base + "\nM=D\n";
            } else if (segment == "temp") {
                asm_code += "@SP\nAM=M-1\nD=M\n@" + std::to_string(5 + index) + "\nM=D\n";
            } else if (segment == "static") {
                asm_code += "@SP\nAM=M-1\nD=M\n@" + filename + "." + std::to_string(index) + "\nM=D\n";
            }
        }

        file << asm_code;
    }

    void write_branch(const std::vector<std::string>& command) {
        const std::string& cmd = command[0];
        std::string target = command[1];
        if (!current_function.empty()) {
            target = current_function + "$" + target;
        }

        std::string asm_code;
        if (cmd == "label") {
            asm_code += "(" + target + ")\n";
        } else if (cmd == "goto") {
            asm_code += "@" + target + "\n0;JMP\n";
        } else if (cmd == "if-goto") {
            asm_code += "@SP\nAM=M-1\nD=M\n@" + target + "\nD;JNE\n";
        }
        file << asm_code;
    }

    void call_function(const std::string& func, int nArgs) {
        std::string asm_code;
        std::string ret_label = (!current_function.empty() ? current_function : func) +
                                "." + std::to_string(call_counter);
        call_counter += 1;

        // push return addr
        asm_code += "@" + ret_label + "\nD=A\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        // push the frame
        for (const std::string& segment : {"LCL", "ARG", "THIS", "THAT"}) {
            asm_code += "@" + segment + "\nD=M\n@SP\nA=M\nM=D\n@SP\nM=M+1\n";
        }
        // reposition ARG and LCL
        asm_code += "@SP\nD=M\n@" + std::to_string(5 + nArgs) + "\nD=D-A\n@ARG\nM=D\n";
        asm_code += "@SP\nD=M\n@LCL\nM=D\n";
        // goto the function & place return label
        asm_code += "@" + func + "\n0;JMP\n";
        asm_code += "(" + ret_label + ")\n";
        file << asm_code;
    }

    void write_functions(const std::vector<std::string>& command) {
        const std::string& cmd = command[0];
        if (cmd == "call") {
            call_function(command[1], std::stoi(command[2]));
        } else if (cmd == "function") {
            std::string funcname = command[1];
            int nvar = std::stoi(command[2]);
            std::string asm_code = "(" + funcname + ")\n";
            current_function = funcname;
            for (int i = 0; i < nvar; ++i) {
                asm_code += "@SP\nA=M\nM=0\n@SP\nM=M+1\n";
            }
            file << asm_code;
        } else if (cmd == "return") {
            std::string asm_code;
            asm_code += "@LCL\nD=M\n@R13\nM=D\n";
            asm_code += "@5\nA=D-A\nD=M\n@R14\nM=D\n";
            asm_code += "@SP\nAM=M-1\nD=M\n@ARG\nA=M\nM=D\n";
            asm_code += "@ARG\nD=M+1\n@SP\nM=D\n";
            for (const std::string& seg : {"THAT", "THIS", "ARG", "LCL"}) {
                asm_code += "@R13\nAM=M-1\nD=M\n@" + seg + "\nM=D\n";
            }
            asm_code += "@R14\nA=M\n0;JMP\n";
            file << asm_code;
        }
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

    bool is_directory = fs::is_directory(input_path);
    bool bootstrap = is_directory;
    std::vector<std::string> vm_files;
    std::string output;

    if (is_directory) {
        for (const auto& entry : fs::directory_iterator(input_path)) {
            if (entry.path().extension() == ".vm") {
                vm_files.push_back(entry.path().string());
            }
        }
        std::sort(vm_files.begin(), vm_files.end());
        output = (fs::path(input_path) / (fs::path(input_path).filename().string() + ".asm")).string();
    } else {
        vm_files.push_back(input_path);
        output = input_path.substr(0, input_path.size() - 3) + ".asm";
    }

    CodeWriter writer(output);
    if (bootstrap) {
        writer.write_bootstrap();
    }

    for (const auto& vm_file : vm_files) {
        Parser parser(vm_file);
        writer.filename = fs::path(vm_file).stem().string();
        writer.current_function = "";

        for (const auto& line : parser.lines) {
            std::string ctype = parser.command_type(line);
            if (ctype == "C_ARITHMETIC") {
                writer.write_arithmetic(line);
            } else if (ctype == "C_PUSH" || ctype == "C_POP") {
                writer.write_push_pop(line);
            } else if (ctype == "C_BRANCH") {
                writer.write_branch(line);
            } else if (ctype == "C_FUNCTION") {
                writer.write_functions(line);
            }
        }
    }

    writer.close();
    return 0;
}
