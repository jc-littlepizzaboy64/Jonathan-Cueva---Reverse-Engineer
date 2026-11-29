#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdint>
#include <iomanip>
#include <algorithm>
#include <cctype>
using namespace std;

struct Instructions { string inst; int code; int functionCode; };
struct RegTable { string reg; int address; };

Instructions instr[5] = {
    {"add", 0, 32}, {"addi", 8, -1}, {"sub", 0, 34},
    {"lw", 35, -1}, {"sw", 43, -1}
};
RegTable registers[6] = {
    {"$0", 0}, {"$t0", 8}, {"$t1", 9}, {"$t2", 10},
    {"$s0", 16}, {"$s1", 17}
};

string registerName(int n) {
    for (const auto &r : registers) if (r.address == n) return r.reg;
    return "$" + to_string(n);
}
string instructionName(uint32_t w) {
    int op = (w >> 26) & 63, fn = w & 63;
    for (const auto &i : instr)
        if (i.code == op && (op != 0 || i.functionCode == fn)) return i.inst;
    return "";
}
bool decode(uint32_t w, string &out) {
    int rs = (w >> 21) & 31, rt = (w >> 16) & 31;
    int rd = (w >> 11) & 31;
    int16_t imm = static_cast<int16_t>(w & 0xffff);
    string name = instructionName(w);
    if (name.empty()) return false;
    if (name == "add" || name == "sub")
        out = name + " " + registerName(rd) + ", " + registerName(rs) + ", " + registerName(rt);
    else if (name == "addi")
        out = name + " " + registerName(rt) + ", " + registerName(rs) + ", " + to_string(imm);
    else if (name == "lw" || name == "sw")
        out = name + " " + registerName(rt) + ", " + to_string(imm) + "(" + registerName(rs) + ")";
    else return false;
    return true;
}
bool parseHexLine(const string &line, uint32_t &word) {
    string s = line;
    s.erase(remove_if(s.begin(), s.end(), [](unsigned char c){return isspace(c);}), s.end());
    if (s.empty()) return false;
    if (s.rfind("0x", 0) == 0 || s.rfind("0X", 0) == 0) s = s.substr(2);
    if (s.size() != 8) return false;
    try {
        size_t used = 0;
        unsigned long v = stoul(s, &used, 16);
        if (used != s.size()) return false;
        word = static_cast<uint32_t>(v);
        return true;
    } catch (...) { return false; }
}
int main(int argc, char *argv[]) {
    if (argc < 2) { cerr << "Usage: reverse <input-file>\n"; return 1; }
    ifstream file(argv[1]);
    if (!file) { cerr << "Error: could not open " << argv[1] << "\n"; return 1; }
    string line; int lineNo = 0;
    while (getline(file, line)) {
        ++lineNo;
        if (line.find_first_not_of(" \t\r\n") == string::npos) continue;
        uint32_t word;
        if (!parseHexLine(line, word)) { cerr << "Line " << lineNo << ": invalid hexadecimal instruction: " << line << "\n"; continue; }
        string decoded;
        if (decode(word, decoded)) cout << decoded << "\n";
        else cerr << "Line " << lineNo << ": unsupported instruction: " << line << "\n";
    }
    return 0;
}
