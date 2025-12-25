#ifndef MEMORY_H
#define MEMORY_H

#include <vector>
#include <string>
using namespace std;

extern vector<vector<int>> Instruction_Memory;
extern vector<vector<int>> DataMemory;

void loadInstructionMemory();
void loadDataMemory();

#endif // MEMORY_H
