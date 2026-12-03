#include <algorithm>
#include <bitset>
#include <cctype>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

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
    std::vector<std::string> lines;

    explicit Parser(const std::string& file) {
        std::ifstream f(file);
        std::string i;
        while (std::getline(f, i)) {
            size_t comment_pos = i.find("//");
            if (comment_pos != std::string::npos) {
                i = i.substr(0, comment_pos);
            }
            std::string cleaned = trim(i);
            if (!cleaned.empty()) {
                lines.push_back(cleaned);
            }
        }
    }

    std::string instruction_type(const std::string& line) const {
        if (!line.empty() && line[0] == '@') {
            return "A_INSTRUCTION";
        } else if (!line.empty() && line[0] == '(') {
            return "L_INSTRUCTION";
        } else {
            return "C_INSTRUCTION";
        }
    }

    std::string deal_with_L(const std::string& line) const {
        std::string label;
        for (char i : line) {
            if (i == '(') continue;
            if (i == ')') break;
            label += i;
        }
        return label;
    }

    std::string deal_with_A(const std::string& line) const {
        return line.substr(1);
    }

    std::string deal_with_C(const std::string& line) const {
        std::string comp_part = line;
        std::string jump_part = "";
        std::string dest_part = "";

        size_t eq_pos = comp_part.find('=');
        if (eq_pos != std::string::npos) {
            dest_part = comp_part.substr(0, eq_pos);
            comp_part = comp_part.substr(eq_pos + 1);
        }
        size_t semi_pos = comp_part.find(';');
        if (semi_pos != std::string::npos) {
            jump_part = comp_part.substr(semi_pos + 1);
            comp_part = comp_part.substr(0, semi_pos);
        }

        static const std::unordered_map<std::string, std::string> comp_dict = {
            {"0", "0101010"},   {"1", "0111111"},   {"-1", "0111010"},  {"D", "0001100"},
            {"A", "0011000"},   {"!D", "0001101"},  {"!A", "0011001"},  {"-D", "0001111"},
            {"-A", "0011011"},  {"D+1", "0011111"}, {"A+1", "0110111"}, {"D-1", "0001110"},
            {"A-1", "0011010"}, {"D+A", "0000010"}, {"D-A", "0010011"}, {"A-D", "0000111"},
            {"D&A", "0000000"}, {"D|A", "0010101"}, {"M", "1011000"},   {"!M", "1011001"},
            {"-M", "1011011"},  {"M+1", "1110111"}, {"M-1", "1011010"}, {"D+M", "1000010"},
            {"D-M", "1010011"}, {"M-D", "1000111"}, {"D&M", "1000000"}, {"D|M", "1010101"}
        };
        static const std::unordered_map<std::string, std::string> dest_dict = {
            {"", "000"},   {"M", "001"},  {"D", "010"},  {"MD", "011"},
            {"DM", "011"}, {"A", "100"},  {"AM", "101"}, {"AD", "110"}, {"ADM", "111"}
        };
        static const std::unordered_map<std::string, std::string> jump_dict = {
            {"", "000"},    {"JGT", "001"}, {"JEQ", "010"}, {"JGE", "011"},
            {"JLT", "100"}, {"JNE", "101"}, {"JLE", "110"}, {"JMP", "111"}
        };

        std::string comp_bin = comp_dict.at(comp_part);
        std::string dest_bin = dest_dict.at(dest_part);
        std::string jump_bin = jump_dict.at(jump_part);

        return "111" + comp_bin + dest_bin + jump_bin;
    }
};

class SymbolTable {
public:
    std::unordered_map<std::string, int> table;

    SymbolTable() {
        table = {
            {"SP", 0}, {"LCL", 1}, {"ARG", 2}, {"THIS", 3}, {"THAT", 4},
            {"SCREEN", 16384}, {"KBD", 24576}
        };
        for (int i = 0; i < 16; ++i) {
            table["R" + std::to_string(i)] = i;
        }
    }

    void addEntry(const std::string& key, int value) {
        table[key] = value;
    }

    bool inSymbolTable(const std::string& key) const {
        return table.find(key) != table.end();
    }

    int getAddress(const std::string& key) const {
        return table.at(key);
    }
};

class Assembler {
public:
    Parser parser;
    SymbolTable symbol;
    std::string input_file;

    explicit Assembler(const std::string& file)
        : parser(file), symbol(), input_file(file) {}

    static bool is_digits(const std::string& s) {
        return !s.empty() && std::all_of(s.begin(), s.end(), [](unsigned char c) {
            return std::isdigit(c);
        });
    }

    void assemble() {
        // first pass
        int rom_address = 0;
        for (const auto& line : parser.lines) {
            if (parser.instruction_type(line) == "L_INSTRUCTION") {
                std::string label = parser.deal_with_L(line);
                symbol.addEntry(label, rom_address);
            } else {
                rom_address += 1;
            }
        }

        // second pass
        std::vector<std::string> binary_output;
        int ram_address = 16;
        for (const auto& line : parser.lines) {
            std::string type = parser.instruction_type(line);
            if (type == "A_INSTRUCTION") {
                std::string value = parser.deal_with_A(line);
                if (is_digits(value)) {
                    int num = std::stoi(value);
                    binary_output.push_back("0" + std::bitset<15>(num).to_string());
                } else {
                    if (!symbol.inSymbolTable(value)) {
                        symbol.addEntry(value, ram_address);
                        ram_address += 1;
                    }
                    int addr = symbol.getAddress(value);
                    binary_output.push_back("0" + std::bitset<15>(addr).to_string());
                }
            } else if (type == "C_INSTRUCTION") {
                binary_output.push_back(parser.deal_with_C(line));
            }
        }

        std::string output_file = input_file.substr(0, input_file.size() - 3) + "hack";
        std::ofstream f(output_file);
        for (const auto& bin : binary_output) {
            f << bin << '\n';
        }
    }
};

int main(int argc, char* argv[]) {
    if (argc > 1) {
        Assembler assembler(argv[1]);
        assembler.assemble();
    }
    return 0;
}
