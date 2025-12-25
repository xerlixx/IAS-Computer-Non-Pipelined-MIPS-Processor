#include "Memory.h"
#include <iostream>
#include <fstream>
using namespace std;

vector<vector<int>> Instruction_Memory;
vector<vector<int>> DataMemory;

vector<int> convertToIntVector(const string &s) {
    vector<int> bits;
    for (char c : s) {
        bits.push_back(c - '0');
    }
    return bits;
}

void loadInstructionMemory() {
    ifstream fin("Machine codes/Fibonacci_machine_code.txt");
    if (!fin.is_open()) {
        cerr << "Failed to open machine code file" << endl;
        return;
    }
    string line;
    while (getline(fin, line)) {
        if (line.size() < 32) continue;
        Instruction_Memory.push_back(convertToIntVector(line.substr(0, 8)));
        Instruction_Memory.push_back(convertToIntVector(line.substr(8, 8)));
        Instruction_Memory.push_back(convertToIntVector(line.substr(16, 8)));
        Instruction_Memory.push_back(convertToIntVector(line.substr(24, 8)));
    }
    fin.close();
}

void loadDataMemory() {
    ifstream fin("Data memories/Fibonacci_data_memory.txt");
    if (!fin.is_open()) {
        cerr << "Failed to open data memory file" << endl;
        return;
    }
    string line;
    while (getline(fin, line)) {
        if (line.size() < 32) continue;
        DataMemory.push_back(convertToIntVector(line.substr(0, 8)));
        DataMemory.push_back(convertToIntVector(line.substr(8, 8)));
        DataMemory.push_back(convertToIntVector(line.substr(16, 8)));
        DataMemory.push_back(convertToIntVector(line.substr(24, 8)));
    }
    fin.close();
}

