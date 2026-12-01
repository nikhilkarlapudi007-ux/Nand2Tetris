#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

static string cleanLine(string line) {
    size_t comment = line.find("//");
    if (comment != string::npos) line.erase(comment);
    line.erase(remove_if(line.begin(), line.end(), [](unsigned char c) { return isspace(c); }), line.end());
    return line;
}

static string bits15(int value) {
    if (value < 0 || value > 32767) throw runtime_error("A-instruction value is outside 0..32767");
    string out(15, '0');
    for (int i = 14; i >= 0; --i) {
        out[i] = (value & 1) ? '1' : '0';
        value >>= 1;
    }
    return out;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        cerr << "Usage: assembler input.asm output.hack\n";
        return 1;
    }

    unordered_map<string, int> symbols = {
        {"SP",0},{"LCL",1},{"ARG",2},{"THIS",3},{"THAT",4},
        {"SCREEN",16384},{"KBD",24576}
    };
    for (int i = 0; i < 16; ++i) symbols["R" + to_string(i)] = i;

    const unordered_map<string, string> comp = {
        {"0","0101010"},{"1","0111111"},{"-1","0111010"},
        {"D","0001100"},{"A","0110000"},{"M","1110000"},
        {"!D","0001101"},{"!A","0110001"},{"!M","1110001"},
        {"-D","0001111"},{"-A","0110011"},{"-M","1110011"},
        {"D+1","0011111"},{"A+1","0110111"},{"M+1","1110111"},
        {"D-1","0001110"},{"A-1","0110010"},{"M-1","1110010"},
        {"D+A","0000010"},{"D+M","1000010"},{"D-A","0010011"},
        {"D-M","1010011"},{"A-D","0000111"},{"M-D","1000111"},
        {"D&A","0000000"},{"D&M","1000000"},{"D|A","0010101"},{"D|M","1010101"}
    };
    const unordered_map<string, string> dest = {
        {"","000"},{"M","001"},{"D","010"},{"MD","011"},
        {"A","100"},{"AM","101"},{"AD","110"},{"AMD","111"}
    };
    const unordered_map<string, string> jump = {
        {"","000"},{"JGT","001"},{"JEQ","010"},{"JGE","011"},
        {"JLT","100"},{"JNE","101"},{"JLE","110"},{"JMP","111"}
    };

    ifstream input(argv[1]);
    if (!input) { cerr << "Cannot open input file: " << argv[1] << "\n"; return 1; }
    vector<string> lines;
    string raw;
    int rom = 0;
    while (getline(input, raw)) {
        string line = cleanLine(raw);
        if (line.empty()) continue;
        if (line.front() == '(' && line.back() == ')') {
            string label = line.substr(1, line.size() - 2);
            if (symbols.count(label)) { cerr << "Duplicate symbol: " << label << "\n"; return 1; }
            symbols[label] = rom;
        } else {
            lines.push_back(line);
            ++rom;
        }
    }

    vector<string> output;
    int nextVariable = 16;
    try {
        for (const string &line : lines) {
            if (line[0] == '@') {
                string value = line.substr(1);
                int address;
                if (!value.empty() && all_of(value.begin(), value.end(), [](unsigned char c) { return isdigit(c); })) {
                    address = stoi(value);
                } else {
                    if (!symbols.count(value)) symbols[value] = nextVariable++;
                    address = symbols.at(value);
                }
                output.push_back("0" + bits15(address));
                continue;
            }

            string destPart, compPart, jumpPart;
            size_t eq = line.find('=');
            size_t semi = line.find(';');
            if (eq != string::npos) destPart = line.substr(0, eq);
            size_t compStart = (eq == string::npos) ? 0 : eq + 1;
            size_t compEnd = (semi == string::npos) ? line.size() : semi;
            compPart = line.substr(compStart, compEnd - compStart);
            if (semi != string::npos) jumpPart = line.substr(semi + 1);
            if (!comp.count(compPart) || !dest.count(destPart) || !jump.count(jumpPart))
                throw runtime_error("Invalid C-instruction: " + line);
            output.push_back("111" + comp.at(compPart) + dest.at(destPart) + jump.at(jumpPart));
        }
    } catch (const exception &e) {
        cerr << "Assembly error: " << e.what() << "\n";
        return 1;
    }

    ofstream result(argv[2]);
    if (!result) { cerr << "Cannot create output file: " << argv[2] << "\n"; return 1; }
    for (const string &instruction : output) result << instruction << '\n';
    cout << "Assembled " << output.size() << " instructions.\n";
    return 0;
}