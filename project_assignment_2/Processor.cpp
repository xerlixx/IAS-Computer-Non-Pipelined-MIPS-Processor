#include "Memory.h"
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <map>
#include <cmath>
using namespace std;

string bitsToString(const vector<int>& bits) {
    string s;
    for (int bit : bits) {
        s.push_back('0' + bit);
    }
    return s;
}

int binaryToSignedInt(const vector<int>& bits, int ans = 0, int c = 0) {
    if(bits.empty()) return ans;
    vector<int> new_bits(bits.begin(), bits.end()-1);
    int last = bits.back();
    if(bits.size() == 1)
        return binaryToSignedInt(new_bits, ans - ((1 << c) * last), c+1);
    else
        return binaryToSignedInt(new_bits, ans + ((1 << c) * last), c+1);
}

int binaryToUnsignedInt(const vector<int>& bits, int ans = 0, int c = 0) {
    if(bits.empty()) return ans;
    vector<int> new_bits(bits.begin(), bits.end()-1);
    int last = bits.back();
    return binaryToUnsignedInt(new_bits, ans + ((1 << c) * last), c+1);
}

vector<int> intToBinary(int n, int size) {
    auto rec = [&](auto self, int x) -> vector<int> {
         if(x <= 1) return vector<int>{x};
         vector<int> ret = self(self, x / 2);
         ret.push_back(x % 2);
         return ret;
    };
    vector<int> L = rec(rec, abs(n));
    if(n < 0) {
        for (int &bit : L) {
            bit = (bit == 1 ? 0 : 1);
        }
        int inv_val = binaryToUnsignedInt(L);
        inv_val += 1;
        vector<int> a = rec(rec, inv_val);
        int len_a = a.size();
        for (int i = 0; i < len_a; i++) {
            L[L.size()-len_a+i] = a[i];
        }
        vector<int> ans(size, 1);
        int Lsize = L.size();
        for (int i = 0; i < Lsize; i++) {
            ans[size - Lsize + i] = L[i];
        }
        return ans;
    } else {
        vector<int> ans(size, 0);
        int Lsize = L.size();
        for (int i = 0; i < Lsize; i++) {
            ans[size - Lsize + i] = L[i];
        }
        return ans;
    }
}

struct InstructionDetails {
    string type;
    vector<int> address;
    vector<int> rs;
    vector<int> rt;
    vector<int> rd;
    vector<int> shamt;
    string funct;
    string opcode;
    vector<int> imm;
    int regWriteValue = 0;
    int regWriteIndex = 0;
    bool memAccess = false;
    bool writeBack = false;
    bool memRead = false;
    bool memWrite = false;
    bool regWrite = false;
    int memReadAddress = 0;
    int memWriteAddress = 0;
    int memWriteValue = 0;
};

string jumpCode = "000010";
vector<string> iTypeOpcodes = {"001000","001100","001101","100011","101011","100000","101000","000100","000101","001010","001111"};
string rTypeCode = "000000";
string pseudoCode = "011100";

int progCounter = 0;
vector<vector<int>> registerFile;
map<int,int> dataAddrMap;
map<int,int> instrAddrMap;

void initialize() {
    for (int i = 0; i < 1000; i++) {
        dataAddrMap[268500992 + i] = i;
    }
    for (int i = 0; i < 200; i++) {
        instrAddrMap[4194304 + i] = i;
    }
    for (int i = 0; i < 32; i++) {
        registerFile.push_back(intToBinary(0, 32));
    }
}

vector<int> fetchInstruction(int pc) {
    cout << ">> Starting instruction fetch" << endl;
    vector<int> instBytes;
    for (int i = 0; i < 4; i++) {
         instBytes.insert(instBytes.end(), Instruction_Memory[pc + i].begin(), Instruction_Memory[pc + i].end());
    }
    cout << "Fetched instruction number " << (pc / 4 + 1) << endl;
    cout << "Instruction bits: " << bitsToString(instBytes) << "\n" << endl;
    return instBytes;
}

InstructionDetails decodeInstruction(const vector<int>& inst) {
    cout << ">> Decoding instruction" << endl;
    InstructionDetails details;
    string opcodePrefix = bitsToString(vector<int>(inst.begin(), inst.begin()+6));
    int bitSum = 0;
    for (int bit : inst) bitSum += bit;
    if(bitSum == 0) {
         details.type = "NOP";
         cout << "No operation detected" << endl << endl;
         return details;
    } else if(opcodePrefix == pseudoCode) {
         details.type = "pseudo";
         cout << "Detected pseudo instruction" << endl;
         details.rs = vector<int>(inst.begin()+6, inst.begin()+11);
         details.rt = vector<int>(inst.begin()+11, inst.begin()+16);
         details.rd = vector<int>(inst.begin()+16, inst.begin()+21);
         details.shamt = vector<int>(inst.begin()+21, inst.begin()+26);
         details.funct = bitsToString(vector<int>(inst.begin()+26, inst.end()));
    } else if(opcodePrefix == jumpCode) {
         details.type = "Jtype";
         cout << "Jump instruction recognized" << endl;
         details.address = vector<int>(inst.begin()+6, inst.end());
    } else if(opcodePrefix == rTypeCode) {
         details.type = "Rtype";
         cout << "R-type instruction identified" << endl;
         details.rs = vector<int>(inst.begin()+6, inst.begin()+11);
         details.rt = vector<int>(inst.begin()+11, inst.begin()+16);
         details.rd = vector<int>(inst.begin()+16, inst.begin()+21);
         details.shamt = vector<int>(inst.begin()+21, inst.begin()+26);
         details.funct = bitsToString(vector<int>(inst.begin()+26, inst.end()));
    } else {
         bool found = false;
         for(auto &op : iTypeOpcodes) {
             if(opcodePrefix == op) { found = true; break; }
         }
         if(found) {
             details.type = "Itype";
             cout << "I-type instruction recognized" << endl;
             details.rs = vector<int>(inst.begin()+6, inst.begin()+11);
             details.rt = vector<int>(inst.begin()+11, inst.begin()+16);
             details.imm = vector<int>(inst.begin()+16, inst.end());
             details.opcode = opcodePrefix;
         } else {
             details.type = "NOP";
             cout << "No operation detected" << endl;
         }
    }
    cout << endl;
    return details;
}

void setControlSignals(InstructionDetails &details, bool memAcc, bool wrBack, bool memRd, bool memWr, bool regWr) {
    details.memAccess = memAcc;
    details.writeBack = wrBack;
    details.memRead = memRd;
    details.memWrite = memWr;
    details.regWrite = regWr;
}

InstructionDetails executeJump(InstructionDetails details) {
    cout << ">> Executing jump instruction" << endl;
    vector<int> addressVector = details.address;
    addressVector.push_back(0);
    addressVector.push_back(0);
    int jumpAddress = binaryToUnsignedInt(addressVector);
    progCounter = instrAddrMap[jumpAddress] - 4;
    cout << "PC updated to " << progCounter << endl;
    setControlSignals(details, false, false, false, false, false);
    return details;
}

InstructionDetails addImmediate(InstructionDetails details) {
    cout << ">> Executing add immediate operation" << endl;
    int regVal = binaryToSignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int immVal = binaryToSignedInt(details.imm);
    int sumVal = regVal + immVal;
    cout << sumVal << " = " << regVal << " + " << immVal << endl;
    details.regWriteValue = sumVal;
    details.regWriteIndex = binaryToUnsignedInt(details.rt);
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails loadWord(InstructionDetails details) {
    cout << ">> Executing load word operation" << endl;
    int baseVal = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int offset = binaryToSignedInt(details.imm);
    int loadAddress = baseVal + offset;
    cout << loadAddress << " = " << baseVal << " + " << offset << endl;
    details.memReadAddress = loadAddress;
    details.regWriteIndex = binaryToUnsignedInt(details.rt);
    setControlSignals(details, true, true, true, false, true);
    return details;
}

InstructionDetails storeWord(InstructionDetails details) {
    cout << ">> Executing store word operation" << endl;
    int baseVal = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int offset = binaryToSignedInt(details.imm);
    int storeAddress = baseVal + offset;
    cout << storeAddress << " = " << baseVal << " + " << offset << endl;
    details.memWriteAddress = storeAddress;
    details.memWriteValue = binaryToSignedInt(registerFile[binaryToUnsignedInt(details.rt)]);
    setControlSignals(details, true, false, false, true, false);
    return details;
}

InstructionDetails branchEqual(InstructionDetails details) {
    cout << ">> Executing branch if equal" << endl;
    int firstVal = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int secondVal = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rt)]);
    cout << firstVal << " and " << secondVal << " are being compared" << endl;
    if(firstVal == secondVal) {
        vector<int> temp = details.imm;
        temp.push_back(0);
        temp.push_back(0);
        progCounter = progCounter + binaryToSignedInt(temp);
        cout << "Next instruction: " << (progCounter/4 + 1) << endl;
    } else {
        cout << "No branch; values differ" << endl;
    }
    setControlSignals(details, false, false, false, false, false);
    return details;
}

InstructionDetails branchNotEqual(InstructionDetails details) {
    cout << ">> Executing branch if not equal" << endl;
    int firstVal = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int secondVal = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rt)]);
    cout << firstVal << " and " << secondVal << " are being compared" << endl;
    if(firstVal != secondVal) {
        vector<int> temp = details.imm;
        temp.push_back(0);
        temp.push_back(0);
        progCounter = progCounter + binaryToSignedInt(temp);
        cout << "Next instruction: " << (progCounter/4 + 1) << endl;
    } else {
        cout << "No branch; values match" << endl;
    }
    setControlSignals(details, false, false, false, false, false);
    return details;
}

InstructionDetails setLessThanImmediate(InstructionDetails details) {
    cout << ">> Executing set less than immediate" << endl;
    details.regWriteIndex = binaryToUnsignedInt(details.rt);
    int regVal = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int immVal = binaryToSignedInt(details.imm);
    cout << "Comparing: " << regVal << " and " << immVal << endl;
    details.regWriteValue = (regVal < immVal) ? 1 : 0;
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails loadUpperImmediate(InstructionDetails details) {
    cout << ">> Executing load upper immediate" << endl;
    details.regWriteIndex = binaryToUnsignedInt(details.rt);
    vector<int> extensionVector(16, 0);
    vector<int> extendedImmediate = details.imm;
    extendedImmediate.insert(extendedImmediate.end(), extensionVector.begin(), extensionVector.end());
    int upperValue = binaryToSignedInt(registerFile[binaryToSignedInt(details.rs)]) + binaryToSignedInt(extendedImmediate);
    details.regWriteValue = upperValue;
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails executeI(InstructionDetails details) {
    if(details.opcode == "001000") return addImmediate(details);
    else if(details.opcode == "100011") return loadWord(details);
    else if(details.opcode == "101011") return storeWord(details);
    else if(details.opcode == "000100") return branchEqual(details);
    else if(details.opcode == "000101") return branchNotEqual(details);
    else if(details.opcode == "001010") return setLessThanImmediate(details);
    else if(details.opcode == "001111") return loadUpperImmediate(details);
    return details;
}

InstructionDetails addOperation(InstructionDetails details) {
    cout << ">> Executing addition" << endl;
    int val1 = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int val2 = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rt)]);
    int sumVal = val1 + val2;
    cout << sumVal << " = " << val1 << " + " << val2 << endl;
    details.regWriteValue = sumVal;
    details.regWriteIndex = binaryToUnsignedInt(details.rd);
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails subOperation(InstructionDetails details) {
    cout << ">> Executing subtraction" << endl;
    int val1 = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int val2 = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rt)]);
    int diffVal = val1 - val2;
    cout << diffVal << " = " << val1 << " - " << val2 << endl;
    details.regWriteValue = diffVal;
    details.regWriteIndex = binaryToUnsignedInt(details.rd);
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails andOperation(InstructionDetails details) {
    cout << ">> Executing bitwise AND" << endl;
    int val1 = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int val2 = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rt)]);
    int result = (val1 && val2) ? 1 : 0;
    cout << val1 << " and " << val2 << " results in " << result << endl;
    details.regWriteValue = result;
    details.regWriteIndex = binaryToUnsignedInt(details.rd);
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails orOperation(InstructionDetails details) {
    cout << ">> Executing bitwise OR" << endl;
    int val1 = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int val2 = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rt)]);
    int result = (val1 || val2) ? 1 : 0;
    cout << val1 << " or " << val2 << " gives " << result << endl;
    details.regWriteValue = result;
    details.regWriteIndex = binaryToUnsignedInt(details.rd);
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails shiftLeftLogical(InstructionDetails details) {
    cout << ">> Executing shift left logical" << endl;
    int shiftAmount = binaryToUnsignedInt(details.shamt);
    vector<int> rtValue = registerFile[binaryToUnsignedInt(details.rt)];
    cout << "Value " << bitsToString(rtValue) << " will be shifted left by " << shiftAmount << " positions" << endl;
    vector<int> shiftedValue(rtValue.begin() + shiftAmount, rtValue.end());
    shiftedValue.insert(shiftedValue.end(), shiftAmount, 0);
    cout << "Result: " << bitsToString(shiftedValue) << endl;
    details.regWriteValue = binaryToSignedInt(shiftedValue);
    details.regWriteIndex = binaryToUnsignedInt(details.rd);
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails shiftRightLogical(InstructionDetails details) {
    cout << ">> Executing shift right logical" << endl;
    int shiftAmount = binaryToUnsignedInt(details.shamt);
    vector<int> rtValue = registerFile[binaryToUnsignedInt(details.rt)];
    cout << "Value " << bitsToString(rtValue) << " will be shifted right by " << shiftAmount << " positions" << endl;
    vector<int> shiftedValue(shiftAmount, 0);
    shiftedValue.insert(shiftedValue.end(), rtValue.begin(), rtValue.end()-shiftAmount);
    details.regWriteValue = binaryToSignedInt(shiftedValue);
    details.regWriteIndex = binaryToUnsignedInt(details.rd);
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails setLessThan(InstructionDetails details) {
    cout << ">> Executing set less than" << endl;
    int val1 = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rs)]);
    int val2 = binaryToUnsignedInt(registerFile[binaryToUnsignedInt(details.rt)]);
    cout << "Comparing " << val1 << " and " << val2 << endl;
    details.regWriteValue = (val1 < val2) ? 1 : 0;
    details.regWriteIndex = binaryToUnsignedInt(details.rd);
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails executeR(InstructionDetails details) {
    if(details.funct == "100000") return addOperation(details);
    else if(details.funct == "100010") return subOperation(details);
    else if(details.funct == "100100") return andOperation(details);
    else if(details.funct == "100101") return orOperation(details);
    else if(details.funct == "000000") return shiftLeftLogical(details);
    else if(details.funct == "000010") return shiftRightLogical(details);
    else if(details.funct == "101010") return setLessThan(details);
    return details;
}

InstructionDetails multiplyInst(InstructionDetails details) {
    cout << ">> Executing multiplication operation" << endl;
    int product = binaryToSignedInt(registerFile[binaryToUnsignedInt(details.rs)]) * binaryToSignedInt(registerFile[binaryToUnsignedInt(details.rt)]);
    details.regWriteValue = product;
    details.regWriteIndex = binaryToUnsignedInt(details.rd);
    setControlSignals(details, false, true, false, false, true);
    return details;
}

InstructionDetails executePseudo(InstructionDetails details) {
    if(details.funct == "000010") return multiplyInst(details);
    return details;
}

InstructionDetails executeNOP(InstructionDetails details) {
    setControlSignals(details, false, false, false, false, false);
    return details;
}

InstructionDetails executeInstruction(InstructionDetails details) {
    cout << ">> Commencing instruction execution" << endl;
    if(details.type == "NOP") details = executeNOP(details);
    else if(details.type == "Jtype") details = executeJump(details);
    else if(details.type == "Itype") details = executeI(details);
    else if(details.type == "Rtype") details = executeR(details);
    else if(details.type == "pseudo") details = executePseudo(details);
    cout << endl;
    return details;
}

InstructionDetails accessMemory(InstructionDetails details) {
    if(details.memAccess) {
        cout << ">> Accessing memory" << endl;
        if(details.memWrite) {
            vector<int> memData = intToBinary(details.memWriteValue, 32);
            cout << details.memWriteValue << " = " << bitsToString(memData) << " will be stored" << endl;
            cout << "Writing to memory index " << dataAddrMap[details.memWriteAddress] << endl;
            int base = dataAddrMap[details.memWriteAddress];
            DataMemory[base]     = vector<int>(memData.begin(), memData.begin()+8);
            DataMemory[base + 1] = vector<int>(memData.begin()+8, memData.begin()+16);
            DataMemory[base + 2] = vector<int>(memData.begin()+16, memData.begin()+24);
            DataMemory[base + 3] = vector<int>(memData.begin()+24, memData.end());
            cout << "Memory write completed" << endl;
        } else if(details.memRead) {
            int base = dataAddrMap[details.memReadAddress];
            vector<int> memData;
            memData.insert(memData.end(), DataMemory[base].begin(), DataMemory[base].end());
            memData.insert(memData.end(), DataMemory[base+1].begin(), DataMemory[base+1].end());
            memData.insert(memData.end(), DataMemory[base+2].begin(), DataMemory[base+2].end());
            memData.insert(memData.end(), DataMemory[base+3].begin(), DataMemory[base+3].end());
            cout << "Memory data retrieved: " << bitsToString(memData) << " = " << binaryToSignedInt(memData) << endl;
            details.regWriteValue = binaryToSignedInt(memData);
            cout << "Memory read complete" << endl;
        }
    } else {
        cout << "Skipping memory access phase" << endl;
    }
    cout << endl;
    return details;
}

void performWriteBack(InstructionDetails details) {
    if(details.writeBack && details.regWrite) {
        cout << ">> Register update phase" << endl;
        cout << "Target register: " << details.regWriteIndex << endl;
        vector<int> binValue = intToBinary(details.regWriteValue, 32);
        cout << bitsToString(binValue) << " = " << binaryToSignedInt(binValue) << " will be stored" << endl;
        registerFile[details.regWriteIndex] = binValue;
        cout << "Register update complete" << endl;
    } else {
        cout << "No register writeback required" << endl;
    }
    cout << "\n---------------------------------------------\n" << endl;
}

int main() {
    loadInstructionMemory();
    loadDataMemory();
    initialize();
    int totalBytes = Instruction_Memory.size();
    while(progCounter < totalBytes) {
        vector<int> fetchedInst = fetchInstruction(progCounter);
        InstructionDetails decodedInst = decodeInstruction(fetchedInst);
        InstructionDetails executedInst = executeInstruction(decodedInst);
        InstructionDetails memAccessedInst = accessMemory(executedInst);
        performWriteBack(memAccessedInst);
        progCounter = progCounter + 4;
    }
    // cout << "Lattice point count: " << binaryToSignedInt(registerFile[2]) << endl;
    cout << "Computed Fib number: " << binaryToSignedInt(registerFile[2]) << endl;
    return 0;
}
