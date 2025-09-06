#include<iostream>
#include<string>
#include<vector>
#include<bitset>
#include<fstream>
#include<filesystem>
#include <iomanip>
#include<map> 
#include <sstream>

using namespace std;

#define MemSize 1000 

struct IFStruct {
    bitset<32>  PC;
    bool        nop;  
};

struct IDStruct {
    bitset<32>  Instr;
    bool        nop;  
};

struct EXStruct {
    bitset<32>  Read_data1;
    bitset<32>  Read_data2;
    bitset<12>  Imm;        
    bitset<5>   Rs;
    bitset<5>   Rt;
    bitset<5>   Wrt_reg_addr;
    bitset<32>  instr;     

    string      alu_op;    
    bool        branch_taken;
    bool        is_branch;
    bool        is_I_type;
    bool        rd_mem;
    bool        wrt_mem; 
    bool        wrt_enable;
    bool        nop;  
};

struct MEMStruct {
    bitset<32>  ALUresult;
    bitset<32>  Store_data;
    bitset<5>   Rs;
    bitset<5>   Rt;    
    bitset<5>   Wrt_reg_addr;
    bitset<32>  instr;     
    bool        rd_mem;
    bool        wrt_mem; 
    bool        wrt_enable;    
    bool        nop;    
};

struct WBStruct {
    bitset<32>  Wrt_data;
    bitset<5>   Rs;
    bitset<5>   Rt;     
    bitset<5>   Wrt_reg_addr;
    bool        wrt_enable;
    bool        nop;     
};

struct stateStruct {
    IFStruct    IF;
    IDStruct    ID;
    EXStruct    EX;
    MEMStruct   MEM;
    WBStruct    WB;
};

class InsMem {
    public:
        string id, ioDir;
        InsMem(string name, string ioDir) {       
            id = name;
            this->ioDir = ioDir;
            IMem.resize(MemSize);
            ifstream imem;
            string line;
            int i=0;
            imem.open(ioDir + "/imem.txt");
            if (imem.is_open()) {
                while (getline(imem,line)) {
                    line.erase(remove_if(line.begin(), line.end(), ::isspace), line.end());
                    if(!line.empty()) {
                        while(line.length() < 8) {
                            line = "0" + line;
                        }
                        try {
                            IMem[i] = bitset<8>(line);
                            i++;
                        } catch (const exception& e) {
                            cout << "Error converting line " << i << ": " << line << endl;
                        }
                    }
                }                    
                cout << "Loaded " << i << " bytes into instruction memory" << endl;
            }
            else {
                cout<<"Unable to open IMEM input file."<<endl;
            }
            imem.close();                     
        }
                
        bitset<32> readInstr(bitset<32> ReadAddress) {    
            string instr_str = "";
            unsigned long addr = ReadAddress.to_ulong();
            if(addr + 3 >= IMem.size()) {
                cout << "Warning: Attempting to read beyond instruction memory at address 0x" 
                    << hex << addr << dec << endl;
                return bitset<32>("11111111111111111111111111111111");
            }
            
            for(int i = 0; i < 4; i++) {
                string byte = IMem[addr + i].to_string();
                while(byte.length() < 8) byte = "0" + byte;
                instr_str += byte;
            }
            return bitset<32>(instr_str);
        }
    private:
        vector<bitset<8> > IMem;     
};

class DataMem {
    public: 
        string id, opFilePath, ioDir;
        
        DataMem(string name, string ioDir) {
            id = name;
            this->ioDir = ioDir;
            DMem.resize(MemSize, bitset<8>("00000000")); 
            opFilePath = ioDir + "/" + name + "_DMEMResult.txt";
            
            ifstream dmem;
            string line;
            int i = 0;
            dmem.open(ioDir + "/dmem.txt");
            if (dmem.is_open()) {
                while (getline(dmem,line)) {
                    line.erase(remove_if(line.begin(), line.end(), ::isspace), line.end());
                    if(!line.empty()) {
                        try {
                            DMem[i] = bitset<8>(line);
                            cout << "Loaded addr " << i << ": " << DMem[i] << endl;
                            i++;
                        } catch (const exception& e) {
                            cout << "Error converting line " << i << ": " << line << endl;
                        }
                    }
                }                    
                cout << "Loaded " << i << " bytes into data memory" << endl;
            }
            dmem.close();          
        }
        
 bitset<32> readDataMem(bitset<32> Address) {
    unsigned long addr = Address.to_ulong();
    
    addr = addr & ~3UL; 
    
    if (addr + 3 >= DMem.size()) {
        cout << "Error: Memory read out of bounds at address 0x" 
             << hex << addr << dec << endl;
        return bitset<32>(0);
    }

    string data = "";
    for (int i = 0; i < 4; i++) {
        data += DMem[addr + i].to_string(); 
    }
    
    cout << "Reading from memory at 0x" << hex << addr << ": 0x" 
         << bitset<32>(data).to_ulong() << dec << endl;
    
    return bitset<32>(data);
}
            
        
void writeDataMem(bitset<32> Address, bitset<32> WriteData) {
    unsigned long addr = Address.to_ulong();
    addr = addr & ~3UL;  

    if (addr + 3 >= DMem.size()) {
        cout << "Error: Memory write out of bounds at address 0x" 
             << hex << addr << dec << endl;
        return;
    }

    cout << "Store operation details:" << endl;
    cout << "Address: 0x" << hex << addr << endl;
    cout << "Data to write: 0x" << WriteData.to_ulong() << endl;

    string data = WriteData.to_string();
    for (int i = 0; i < 4; i++) {
        DMem[addr + i] = bitset<8>(data.substr(i * 8, 8));
        cout << "Byte " << i << " at addr 0x" << hex << (addr + i) 
             << ": " << DMem[addr + i] << dec << endl;
    }

    string verify = "";
    for (int i = 0; i < 4; i++) {
        verify += DMem[addr + i].to_string();
    }
    cout << "Verified write: 0x" << hex << bitset<32>(verify).to_ulong() << dec << endl;
}                       
        void outputDataMem() {
    ofstream dmemout(opFilePath, std::ios_base::trunc);

    if (dmemout.is_open()) {
        for (size_t j = 0; j < DMem.size(); j++) {
            dmemout << DMem[j].to_string() << endl;
        }
        dmemout.flush();
        dmemout.close();
    } else {
        cout << "Unable to open " << opFilePath << " for writing." << endl;
    }
}

    private:
        vector<bitset<8> > DMem;
};

class RegisterFile {
    public:
        RegisterFile(string name, string ioDir) {
            this->ioDir = ioDir;
            this->name = name;
            outputFile = ioDir + "/" + name + "_RFResult.txt";  
            Registers.resize(32);  
            Registers[0] = bitset<32>(0);  
            
            ofstream rfout(outputFile.c_str(), std::ios_base::trunc);
            if (!rfout.is_open()) {
                cout << "Error: Cannot create RF output file at: " << outputFile << endl;
                cout << "Current directory: " << ioDir << endl;
            } else {
                rfout.close();
            }
        }
        
        bitset<32> readRF(bitset<5> Reg_addr) {   
            unsigned long reg_num = Reg_addr.to_ulong();
            if (reg_num == 0) {  
                return bitset<32>(0);
            }
            return Registers[reg_num];
        }
    
        void writeRF(bitset<5> Reg_addr, bitset<32> Wrt_reg_data) {
            unsigned long reg_num = Reg_addr.to_ulong();
            if (reg_num != 0) {  
                Registers[reg_num] = Wrt_reg_data;
            }
        }
         
        void outputRF(int cycle) {
            ofstream rfout;
            if (cycle == 0) {
                rfout.open(outputFile.c_str(), std::ios_base::trunc);  
            } else {
                rfout.open(outputFile.c_str(), std::ios_base::app);    
            }
                
            if (rfout.is_open()) {
                rfout << "----------------------------------------------------------------------" << endl;
                
                rfout << "State of RF after executing cycle:" << cycle << endl;
                
                for (int j = 0; j < 32; j++) {
                    if (j == 0) {
                        rfout << "00000000000000000000000000000000" << endl;  
                    } else {
                        rfout << Registers[j].to_string() << endl;  
                    }
                }
                
                rfout.close();
            } else {
                cout << "Error: Unable to open " << outputFile << " for writing at cycle " << cycle << endl;
            }
        } 
            
    private:
        vector<bitset<32> > Registers;
        string outputFile;
        string ioDir;
        string name; 
};

class Core {
    public:
        RegisterFile myRF;
        uint32_t cycle;
        bool halted;
        string ioDir;
        struct stateStruct state, nextState;
        InsMem& ext_imem;  
        DataMem& ext_dmem; 
        
        Core(string ioDir, InsMem& imem, DataMem& dmem) :  
            myRF("",ioDir), ext_imem(imem), ext_dmem(dmem) {
            this->ioDir = ioDir;
            cycle = 0;
            halted = false;
        }
        
        virtual void step() {}
        virtual void printState(stateStruct state, int cycle) {}
};

class SingleStageCore : public Core {
    public:
        SingleStageCore(string ioDir, InsMem& imem, DataMem& dmem) :  
            Core(ioDir, imem, dmem), opFilePath(ioDir + "/StateResult_SS.txt") {
                myRF = RegisterFile("SS", ioDir);
                total_instructions = 0;
        }

        uint32_t getInstructionCount() {
            return total_instructions;
        }

        void step() {
    nextState = state;
    
    if (!halted) {
        bitset<32> instruction = ext_imem.readInstr(state.IF.PC);
        
        cout << "\n=== Instruction Decode ===" << endl;
        cout << "PC: 0x" << hex << state.IF.PC.to_ulong() << endl;
        cout << "Raw instruction: 0x" << instruction.to_ulong() << dec << endl;
        
        string instr_str = instruction.to_string();
        bitset<7> opcode(instr_str.substr(25, 7));
        bitset<5> rd(instr_str.substr(20, 5));
        bitset<3> funct3(instr_str.substr(17, 3));
        bitset<5> rs1(instr_str.substr(12, 5));
        bitset<5> rs2(instr_str.substr(7, 5));
        bitset<7> funct7(instr_str.substr(0, 7));
        
        cout << "Opcode: " << opcode << endl;
        cout << "rd: " << rd.to_ulong() << endl;
        cout << "funct3: " << funct3 << endl;
        cout << "rs1: " << rs1.to_ulong() << endl;
        cout << "rs2: " << rs2.to_ulong() << endl;
        cout << "funct7: " << funct7 << endl;
        
        bitset<32> rs1_val = myRF.readRF(rs1);
        bitset<32> rs2_val = myRF.readRF(rs2);
        
        cout << "rs1_val: 0x" << hex << rs1_val.to_ulong() << endl;
        cout << "rs2_val: 0x" << hex << rs2_val.to_ulong() << dec << endl;
        
        bitset<32> result;
        bool write_enable = false;
        bool mem_read = false;
        bool mem_write = false;
        bool is_branch = false;
        bool branch_taken = false;

        if (opcode.to_string() == "1111111") {
            cout << "HALT instruction detected" << endl;
            halted = true;
            nextState.IF.nop = true;
            total_instructions++; 
        } else {
            total_instructions++;
            
            if (opcode.to_string() == "0000011") {  
                cout << "\n=== Load Word Instruction ===" << endl;
                string imm = instr_str.substr(0, 12);
                bitset<32> imm_ext(string(20, imm[0]) + imm);
                bitset<32> addr = bitset<32>(rs1_val.to_ulong() + imm_ext.to_ulong());
                result = ext_dmem.readDataMem(addr);
                write_enable = true;
                mem_read = true;
            }
            else if (opcode.to_string() == "0100011") {  
                cout << "\n=== Store Word Instruction ===" << endl;
                string imm = instr_str.substr(0, 7) + instr_str.substr(20, 5);
                bitset<32> imm_ext(string(20, imm[0]) + imm);
                bitset<32> addr = bitset<32>(rs1_val.to_ulong() + imm_ext.to_ulong());
                
                cout << "Store operation details:" << endl;
                cout << "Base address (RS1): 0x" << hex << rs1_val.to_ulong() << endl;
                cout << "Immediate offset: 0x" << imm_ext.to_ulong() << endl;
                cout << "Final address: 0x" << addr.to_ulong() << endl;
                cout << "Store data (RS2): 0x" << rs2_val.to_ulong() << dec << endl;
                
                ext_dmem.writeDataMem(addr, rs2_val);
                mem_write = true;
            }
            else if (opcode.to_string() == "0110011") {  
                write_enable = true;
                
                if (funct3.to_string() == "000") {  
                    if (funct7.to_string() == "0000000") {  
                        result = bitset<32>(rs1_val.to_ulong() + rs2_val.to_ulong());
                    }
                    else if (funct7.to_string() == "0100000") {  
                        result = bitset<32>(rs1_val.to_ulong() - rs2_val.to_ulong());
                    }
                }
                else if (funct3.to_string() == "100") {  
                    result = rs1_val ^ rs2_val;
                }
                else if (funct3.to_string() == "110") {  
                    result = rs1_val | rs2_val;
                }
                else if (funct3.to_string() == "111") {  
                    result = rs1_val & rs2_val;
                }
            }
            else if (opcode.to_string() == "0010011") {  
                write_enable = true;
                string imm = instr_str.substr(0, 12);
                bitset<32> imm_ext(string(20, imm[0]) + imm);
                
                if (funct3.to_string() == "000") {  
                    result = bitset<32>(rs1_val.to_ulong() + imm_ext.to_ulong());
                }
                else if (funct3.to_string() == "100") {  
                    result = rs1_val ^ imm_ext;
                }
                else if (funct3.to_string() == "110") {  
                    result = rs1_val | imm_ext;
                }
                else if (funct3.to_string() == "111") {  
                    result = rs1_val & imm_ext;
                }
            }
            else if (opcode.to_string() == "1101111") {  
                result = bitset<32>(state.IF.PC.to_ulong() + 4);
                write_enable = true;
                
                string imm = instr_str[0] + instr_str.substr(12, 8) + 
                           instr_str[11] + instr_str.substr(1, 10) + "0";
                bitset<32> offset(string(11, imm[0]) + imm);
                nextState.IF.PC = bitset<32>(state.IF.PC.to_ulong() + offset.to_ulong());
                cout << "JAL to PC: 0x" << hex << nextState.IF.PC.to_ulong() << dec << endl;
                is_branch = true;
                branch_taken = true;
            }
            else if (opcode.to_string() == "1100011") {  
                string imm;
        imm.push_back(instr_str[0]);     
        imm.push_back(instr_str[24]);   
        imm.append(instr_str.substr(1, 6));  
        imm.append(instr_str.substr(20, 4)); 
        imm.push_back('0');  
                bitset<32> offset(string(19, imm[0]) + imm);
                is_branch = true;
                
                if (funct3.to_string() == "000") {  
                    if (rs1_val == rs2_val) {
                        nextState.IF.PC = bitset<32>(state.IF.PC.to_ulong() + offset.to_ulong());
                        branch_taken = true;
                    }
                }
                else if (funct3.to_string() == "001") {  
                    if (rs1_val != rs2_val) {
                        nextState.IF.PC = bitset<32>(state.IF.PC.to_ulong() + offset.to_ulong());
                        branch_taken = true;
                    }
                }
            }

            if (write_enable && rd.to_ulong() != 0) {
                cout << "\n=== Register Writeback ===" << endl;
                cout << "Writing to R" << rd.to_ulong() << endl;
                cout << "Value: 0x" << hex << result.to_ulong() << dec << endl;
                myRF.writeRF(rd, result);
            }
            
            if (!is_branch || !branch_taken) {
                nextState.IF.PC = bitset<32>(state.IF.PC.to_ulong() + 4);
            }
            cout << "\nNext PC: 0x" << hex << nextState.IF.PC.to_ulong() << dec << endl;
        }
    }

    myRF.outputRF(cycle);
    printState(nextState, cycle);
    state = nextState;
    
    if (!halted) {
        ext_dmem.outputDataMem();
    }
    
    cycle++;
}

    void printState(stateStruct state, int cycle) {
        ofstream printstate;
        if (cycle == 0)
            printstate.open(opFilePath, std::ios_base::trunc);
        else 
            printstate.open(opFilePath, std::ios_base::app);

        if (printstate.is_open()) {
            printstate << "----------------------------------------------------------------------" << endl;
            printstate << "State after executing cycle: " << cycle << endl;
            printstate << "IF.PC: " << state.IF.PC.to_ulong() << endl;
            printstate << "IF.nop: " << (state.IF.nop ? "True" : "False") << endl;
        }
        else cout << "Unable to open SS StateResult output file." << endl;
        printstate.close();
    }
    private:
        string opFilePath;
        uint32_t total_instructions;
};
class PipelinedCore : public Core {
    public:
        PipelinedCore(string ioDir, InsMem& imem, DataMem& dmem) : 
            Core(ioDir, imem, dmem), opFilePath(ioDir + "/StateResult_FS.txt") {
            initAluOpMap();
            myRF = RegisterFile("FS", ioDir);
            halted = false;
            cycle = 0;
            total_instructions = 0;
            stalls = 0;
            branch_stalls = 0;
            pipeline_started = false;
            pipeline_flushed = false;
            
            state.IF.nop = false;
            state.IF.PC = bitset<32>(0);
            
            state.ID.nop = true;
            state.ID.Instr = bitset<32>(0);
            
            state.EX.nop = true;
            state.EX.Read_data1 = bitset<32>(0);
            state.EX.Read_data2 = bitset<32>(0);
            state.EX.Imm = bitset<12>(0);
            state.EX.Rs = bitset<5>(0);
            state.EX.Rt = bitset<5>(0);
            state.EX.Wrt_reg_addr = bitset<5>(0);
            state.EX.is_I_type = false;
            state.EX.rd_mem = false;
            state.EX.wrt_mem = false;
            state.EX.alu_op = "00";
            state.EX.wrt_enable = false;
            
            state.MEM.nop = true;
            state.MEM.ALUresult = bitset<32>(0);
            state.MEM.Store_data = bitset<32>(0);
            state.MEM.Rs = bitset<5>(0);
            state.MEM.Rt = bitset<5>(0);
            state.MEM.Wrt_reg_addr = bitset<5>(0);
            state.MEM.rd_mem = false;
            state.MEM.wrt_mem = false;
            state.MEM.wrt_enable = false;
            
            state.WB.nop = true;
            state.WB.Wrt_data = bitset<32>(0);
            state.WB.Rs = bitset<5>(0);
            state.WB.Rt = bitset<5>(0);
            state.WB.Wrt_reg_addr = bitset<5>(0);
            state.WB.wrt_enable = false;
            
            nextState = state;
        }

        bool isPipelineDrained() {
            bool drained = state.IF.nop && state.ID.nop && 
                          state.EX.nop && state.MEM.nop && state.WB.nop;
            
            if (drained) {
                cout << "Pipeline is fully drained" << endl;
            } else {
                cout << "Pipeline stages remaining:" << endl;
                if (!state.IF.nop) cout << "IF active" << endl;
                if (!state.ID.nop) cout << "ID active" << endl;
                if (!state.EX.nop) cout << "EX active" << endl;
                if (!state.MEM.nop) cout << "MEM active" << endl;
                if (!state.WB.nop) cout << "WB active" << endl;
            }
            
            return drained;
        }

        void step() {
            if (halted && isPipelineDrained()) {
                cout << "Pipeline fully drained after HALT" << endl;
                return;
            }

            nextState = state;
            
            writeBack();
            memory();
            execute();

            bool stall = checkHazards();
            
            if (!stall) {
                instructionDecode();
            
                if (!halted) {
                    bitset<32> next_instr = ext_imem.readInstr(state.IF.PC);
                    
                    cout << "\nFetching instruction at PC: 0x" 
                         << hex << state.IF.PC.to_ulong() << dec << endl;
                    cout << "Instruction: " << next_instr << endl;
                    
                    if (next_instr == bitset<32>(string(32, '1'))) {
                        halted = true;
                        nextState.IF.nop = true;
                        nextState.ID.nop = true;  
                        total_instructions++; 

                    } else {
                        nextState.ID.Instr = next_instr;
                        nextState.ID.nop = false;
                        nextState.IF.PC = bitset<32>(state.IF.PC.to_ulong() + 4);
                        cout << "Updated PC to: 0x" << hex << nextState.IF.PC.to_ulong() << dec << endl;
                    }
                }
            } else {
                nextState.ID = state.ID;
                nextState.IF = state.IF;
                cout << "Pipeline stalled due to hazard" << endl;
            }

            myRF.outputRF(cycle);
            printState(nextState, cycle);
            state = nextState;
            
            if (!state.MEM.nop && (state.MEM.wrt_mem || state.MEM.rd_mem)) {
                ext_dmem.outputDataMem();
            }
            
            cout << "\nPipeline status after cycle " << cycle << ":" << endl;
            cout << "IF: " << (state.IF.nop ? "NOP" : "Valid") 
                 << " PC=0x" << hex << state.IF.PC.to_ulong() << dec << endl;
            cout << "ID: " << (state.ID.nop ? "NOP" : "Valid") << endl;
            cout << "EX: " << (state.EX.nop ? "NOP" : "Valid") 
                 << (!state.EX.nop ? " Op=" + state.EX.alu_op : "") << endl;
            cout << "MEM: " << (state.MEM.nop ? "NOP" : "Valid")
                 << (!state.MEM.nop ? (state.MEM.wrt_mem ? " (Store)" : 
                    (state.MEM.rd_mem ? " (Load)" : "")) : "") << endl;
            cout << "WB: " << (state.WB.nop ? "NOP" : "Valid")
                 << (!state.WB.nop && state.WB.wrt_enable ? 
                    " Writing R" + to_string(state.WB.Wrt_reg_addr.to_ulong()) : "") << endl;
            
            cycle++;
        }

        uint32_t getInstructionCount() {
            return total_instructions;
        }

        uint32_t getCycles() {
            return cycle;
        }

    private:
        string opFilePath;
        uint32_t total_instructions;
        uint32_t total_stalls;
        uint32_t branch_stalls;
        uint32_t stalls;
        bool pipeline_started;
        bool pipeline_flushed;
        map<string, string> aluOpMap;

        void initAluOpMap() {
            aluOpMap["ADD"] = "00";
            aluOpMap["SUB"] = "01";
            aluOpMap["XOR"] = "10";
            aluOpMap["OR"] = "11";
            aluOpMap["AND"] = "11";
            aluOpMap["LOAD"] = "00";
            aluOpMap["STORE"] = "00";
            aluOpMap["BEQ"] = "00";
            aluOpMap["BNE"] = "00";
            aluOpMap["JAL"] = "00";
        }

        string getAluOpCode(const string& alu_op) {
            if (alu_op == "ADD" || alu_op == "LOAD" || alu_op == "STORE" || 
                alu_op == "BEQ" || alu_op == "BNE" || alu_op == "JAL") {
                return "00";
            } else if (alu_op == "SUB") {
                return "01";
            } else if (alu_op == "XOR") {
                return "10";
            } else if (alu_op == "OR" || alu_op == "AND") {
                return "11";
            }
            return "00";
        }

        string formatRegAddr(const bitset<5>& addr) {
            stringstream ss;
            ss << setfill('0') << setw(5) << addr.to_string();
            return ss.str();
        }

        void debugPrint(const string& stage, const string& msg) {
        #ifdef DEBUG
        cout << "Cycle " << cycle << " - " << stage << ": " << msg << endl;
        #endif
        }

        bool isLoad(bitset<7> opcode) {
            return opcode.to_string() == "0000011";
        }
        
        bool isStore(bitset<7> opcode) {
            return opcode.to_string() == "0100011";
        }
        
        bool isBranch(bitset<7> opcode) {
            return opcode.to_string() == "1100011";
        }

        bool isJAL(bitset<7> opcode) {
            return opcode.to_string() == "1101111";
        }

        bitset<32> signExtend(bitset<16> imm, unsigned size) {
            string imm_str = imm.to_string();
            return bitset<32>(string(32 - size, imm_str[0]) + imm_str.substr(imm_str.length() - size));
        }

        string signExtendImm(const bitset<12>& imm) {
            string imm_str = imm.to_string();
            return string(20, imm_str[0]) + imm_str;
        }
    
        void handleRType(bitset<3> funct3, bitset<7> funct7, bitset<5> rd) {
            nextState.EX.wrt_enable = true;
            nextState.EX.Wrt_reg_addr = rd;
            
            if (funct3.to_string() == "000") {
                if (funct7.to_string() == "0000000") {
                    nextState.EX.alu_op = "ADD";
                } else if (funct7.to_string() == "0100000") {
                    nextState.EX.alu_op = "SUB";
                }
            }
            else if (funct3.to_string() == "100") nextState.EX.alu_op = "XOR";
            else if (funct3.to_string() == "110") nextState.EX.alu_op = "OR";
            else if (funct3.to_string() == "111") nextState.EX.alu_op = "AND";
        }

        bitset<32> calculateBranchTarget(string imm, bitset<32> pc) {
            string rearranged = string(1, imm[0]) + 
                            string(1, imm[11]) + 
                            imm.substr(1, 6) + 
                            imm.substr(12, 4);
            bitset<32> offset(string(19, rearranged[0]) + rearranged);
            unsigned long target = pc.to_ulong() + offset.to_ulong();
            return bitset<32>(target);
        }

        bitset<32> calculateJALTarget(string imm, bitset<32> pc) {
            string rearranged = string(1, imm[0]) + 
                            imm.substr(12, 8) + 
                            string(1, imm[11]) + 
                            imm.substr(1, 10);
            bitset<32> offset(string(11, rearranged[0]) + rearranged + "0");
            unsigned long target = pc.to_ulong() + offset.to_ulong();
            return bitset<32>(target);
        }


    void instructionFetch() {
        if (!state.IF.nop) {
            bitset<32> instr = ext_imem.readInstr(state.IF.PC);
            cout << "\nIF Stage - Cycle " << cycle << ": PC = 0x" 
                << hex << state.IF.PC.to_ulong() << dec << endl;
            
            if (instr.to_string().substr(25, 7) == "1111111") {
                cout << "HALT instruction detected at PC: 0x" 
                    << hex << state.IF.PC.to_ulong() << dec << endl;
                nextState.IF.nop = true;  
                halted = true; 
                return;
            }

            if (!checkHazards()) {
                nextState.ID.Instr = instr;
                nextState.ID.nop = false;
                nextState.IF.PC = bitset<32>(state.IF.PC.to_ulong() + 4);
                cout << "Fetched instruction: " << instr << endl;
                cout << "Updated PC to: 0x" << hex << nextState.IF.PC.to_ulong() << dec << endl;
            } else {
                cout << "Stall detected - preserving IF stage state" << endl;
            }
        }
    }

    bitset<32> getForwardedValue(bitset<5> reg_addr, bool isStore = false) {
        if (reg_addr.none()) return bitset<32>(0);
        
        if (!state.MEM.nop && state.MEM.wrt_enable && state.MEM.Wrt_reg_addr == reg_addr) {
            if (state.MEM.rd_mem) {
                return ext_dmem.readDataMem(state.MEM.ALUresult);
            }
            return state.MEM.ALUresult;
        }
        
        if (!state.WB.nop && state.WB.wrt_enable && state.WB.Wrt_reg_addr == reg_addr) {
            return state.WB.Wrt_data;
        }
        
        return myRF.readRF(reg_addr);
    }

    void instructionDecode() {
        if (state.ID.nop) {
            nextState.EX.nop = true;
            nextState.EX.instr = bitset<32>(0);
            return;
        }

        nextState.EX.is_I_type = false;
        nextState.EX.rd_mem = false;
        nextState.EX.wrt_mem = false;
        nextState.EX.wrt_enable = false;
        nextState.EX.is_branch = false;
        nextState.EX.branch_taken = false;
        nextState.EX.instr = state.ID.Instr;
        nextState.EX.nop = false;

        string instr = state.ID.Instr.to_string();
        bitset<7> opcode(instr.substr(25, 7));
        bitset<5> rd(instr.substr(20, 5));
        bitset<3> funct3(instr.substr(17, 3));
        bitset<5> rs1(instr.substr(12, 5));
        bitset<5> rs2(instr.substr(7, 5));
        bitset<7> funct7(instr.substr(0, 7));
        
        bool isStoreInstr = isStore(opcode);
        bitset<32> rs1_val = getForwardedValue(rs1);
        bitset<32> rs2_val = getForwardedValue(rs2, isStoreInstr);
        
        nextState.EX.Read_data1 = rs1_val;
        nextState.EX.Read_data2 = rs2_val;
        nextState.EX.Rs = rs1;
        nextState.EX.Rt = rs2;
        nextState.EX.Wrt_reg_addr = rd;

        if (isLoad(opcode)) {
            nextState.EX.is_I_type = true;
            nextState.EX.rd_mem = true;
            nextState.EX.wrt_enable = true;
            nextState.EX.Rt = bitset<5>(0);
            string imm = instr.substr(0, 12);
            string extended_imm = string(4, imm[0]) + imm;
            nextState.EX.Imm = bitset<12>(imm);
            nextState.EX.alu_op = "LOAD";
        }
        else if (isStore(opcode)) {
            nextState.EX.is_I_type = true;
            nextState.EX.wrt_mem = true;
            nextState.EX.Wrt_reg_addr = bitset<5>(0);
            string imm_11_5 = instr.substr(0, 7);
            string imm_4_0 = instr.substr(20, 5);
            string imm = imm_11_5 + imm_4_0;
            nextState.EX.Imm = bitset<12>(imm);
            nextState.EX.alu_op = "STORE";
        }
        else if (opcode.to_string() == "0110011") {
            nextState.EX.wrt_enable = true;
            nextState.EX.is_I_type = false;
            if (funct3.to_string() == "000") {
                nextState.EX.alu_op = (funct7.to_string() == "0000000") ? "ADD" : "SUB";
            }
            else if (funct3.to_string() == "100") {
                nextState.EX.alu_op = "XOR";
            }
            else if (funct3.to_string() == "110") {
                nextState.EX.alu_op = "OR";
            }
            else if (funct3.to_string() == "111") {
                nextState.EX.alu_op = "AND";
            }
        }
        else if (opcode.to_string() == "0010011") {
            nextState.EX.is_I_type = true;
            nextState.EX.wrt_enable = true;
            
            string imm = instr.substr(0, 12);
            nextState.EX.Imm = bitset<12>(imm);
            
            if (funct3.to_string() == "000") nextState.EX.alu_op = "ADD";
            else if (funct3.to_string() == "100") nextState.EX.alu_op = "XOR";
            else if (funct3.to_string() == "110") nextState.EX.alu_op = "OR";
            else if (funct3.to_string() == "111") nextState.EX.alu_op = "AND";
            
            cout << "I-type arithmetic operation: " << nextState.EX.alu_op << endl;
            cout << "Source register R" << rs1.to_ulong() << endl;
            cout << "Immediate value: 0x" << hex << nextState.EX.Imm.to_ulong() << dec << endl;
        }
        else if (opcode.to_string() == "1101111") {
            nextState.EX.wrt_enable = true;
            nextState.EX.is_branch = true;
            
            string imm = "";
            imm.push_back(instr[0]);
            imm.append(instr.substr(12, 8));
            imm.push_back(instr[11]);
            imm.append(instr.substr(1, 10));
            imm.push_back('0');
            
            string imm_12 = imm.substr(imm.length() - 12);
            nextState.EX.Imm = bitset<12>(imm_12);
            nextState.EX.alu_op = "JAL";
        }
        else if (opcode.to_string() == "1100011") {
            nextState.EX.is_branch = true;
            
            string imm = "";
            imm.push_back(instr[0]);
            imm.push_back(instr[24]);
            imm.append(instr.substr(1, 6));
            imm.append(instr.substr(20, 4));
            imm.push_back('0');
            
            string imm_12 = imm.substr(imm.length() - 12);
            nextState.EX.Imm = bitset<12>(imm_12);
            
            if (funct3.to_string() == "000") nextState.EX.alu_op = "BEQ";
            else if (funct3.to_string() == "001") nextState.EX.alu_op = "BNE";
        }

        cout << "\nInstruction Decode Results:" << endl;
        cout << "Operation: " << nextState.EX.alu_op << endl;
        cout << "Is I-type: " << (nextState.EX.is_I_type ? "Yes" : "No") << endl;
        cout << "Write Enable: " << (nextState.EX.wrt_enable ? "Yes" : "No") << endl;
        if (nextState.EX.is_I_type) {
            cout << "Immediate: 0x" << hex << nextState.EX.Imm.to_ulong() << dec << endl;
        }
    }
    void execute() {
        if (state.EX.nop) {
            nextState.MEM.nop = true;
            nextState.MEM.instr = bitset<32>(0);
            return;
        }

        cout << "\nEX Stage - Cycle " << cycle << endl;
        cout << "Instruction type: " << state.EX.alu_op << endl;

        bitset<32> alu_in1 = state.EX.Read_data1;
        bitset<32> alu_in2 = state.EX.Read_data2;
        nextState.MEM.instr = state.EX.instr;
        nextState.MEM.nop = false;
        bool branch_taken = false;

        cout << "\nDebug - Execute Stage Values:" << endl;
        cout << "ALU Op: " << state.EX.alu_op << endl;
        cout << "RS1 Value: 0x" << hex << alu_in1.to_ulong() << endl;
        cout << "RS2 Value: 0x" << hex << alu_in2.to_ulong() << dec << endl;
        cout << "Is I-type: " << state.EX.is_I_type << endl;

        updateForwarding(alu_in1, alu_in2);

        cout << "Initial values:" << endl;
        cout << "RS1 (R" << state.EX.Rs.to_ulong() << "): 0x"
            << hex << alu_in1.to_ulong() << dec << endl;
        cout << "RS2 (R" << state.EX.Rt.to_ulong() << "): 0x"
            << hex << alu_in2.to_ulong() << dec << endl;

        if (state.EX.is_I_type) {
            cout << "Original immediate value: 0x" << hex << state.EX.Imm.to_ulong() << dec << endl;
            string imm_str = state.EX.Imm.to_string();
            bitset<32> extended_imm(string(20, imm_str[0]) + imm_str);
            alu_in2 = extended_imm;
            cout << "I-type instruction, sign-extended immediate: 0x"
                << hex << alu_in2.to_ulong() << dec << endl;
        }

        if (state.EX.alu_op == "LOAD" || state.EX.alu_op == "STORE") {
            unsigned long addr_val = alu_in1.to_ulong() + alu_in2.to_ulong();
            nextState.MEM.ALUresult = bitset<32>(addr_val);
            nextState.MEM.Store_data = state.EX.Read_data2;
            cout << "ADD/LOAD/STORE operation: 0x" << hex << alu_in1.to_ulong()
                << " + 0x" << alu_in2.to_ulong()
                << " = 0x" << nextState.MEM.ALUresult.to_ulong() << dec << endl;
        }
        else if (state.EX.alu_op == "ADD") {
            nextState.MEM.ALUresult = bitset<32>(alu_in1.to_ulong() + alu_in2.to_ulong());
            cout << "ADD operation result: 0x" << hex << nextState.MEM.ALUresult.to_ulong() << dec << endl;
        }
        else if (state.EX.alu_op == "SUB") {
            nextState.MEM.ALUresult = bitset<32>(alu_in1.to_ulong() - alu_in2.to_ulong());
            cout << "SUB operation result: 0x" << hex << nextState.MEM.ALUresult.to_ulong() << dec << endl;
        }
        else if (state.EX.alu_op == "AND") {
            nextState.MEM.ALUresult = alu_in1 & alu_in2;
            cout << "AND operation result: 0x" << hex << nextState.MEM.ALUresult.to_ulong() << dec << endl;
        }
        else if (state.EX.alu_op == "OR") {
            nextState.MEM.ALUresult = alu_in1 | alu_in2;
            cout << "OR operation result: 0x" << hex << nextState.MEM.ALUresult.to_ulong() << dec << endl;
        }
        else if (state.EX.alu_op == "XOR") {
            nextState.MEM.ALUresult = alu_in1 ^ alu_in2;
            cout << "XOR operation result: 0x" << hex << nextState.MEM.ALUresult.to_ulong() << dec << endl;
        }
        else if (state.EX.alu_op == "BEQ" || state.EX.alu_op == "BNE") {
            bool condition_met;
            if (state.EX.alu_op == "BEQ") {
                condition_met = (alu_in1 == alu_in2);
            } else {
                condition_met = (alu_in1 != alu_in2);
            }

            if (condition_met) {
                string imm = state.EX.Imm.to_string();
                bitset<32> offset(string(20, imm[0]) + imm);
                unsigned long target = state.IF.PC.to_ulong() + offset.to_ulong();
                nextState.MEM.ALUresult = bitset<32>(target);
                branch_taken = true;
                
                nextState.IF.PC = nextState.MEM.ALUresult;
                nextState.ID.nop = true;
                nextState.EX.nop = true;
            }
        }
        else if (state.EX.alu_op == "JAL") {
            nextState.MEM.ALUresult = bitset<32>(state.IF.PC.to_ulong() + 4);
            
            string imm = state.EX.Imm.to_string();
            bitset<32> offset(string(20, imm[0]) + imm);
            unsigned long target = state.IF.PC.to_ulong() + offset.to_ulong();
            
            nextState.IF.PC = bitset<32>(target);
            nextState.ID.nop = true;
            nextState.EX.nop = true;
            branch_taken = true;
        }

        cout << "Result: 0x" << hex << nextState.MEM.ALUresult.to_ulong() << dec << endl;

        nextState.MEM.Rs = state.EX.Rs;
        nextState.MEM.Rt = state.EX.Rt;
        nextState.MEM.Wrt_reg_addr = state.EX.Wrt_reg_addr;
        nextState.MEM.rd_mem = state.EX.rd_mem;
        nextState.MEM.wrt_mem = state.EX.wrt_mem;
        nextState.MEM.wrt_enable = state.EX.wrt_enable;
        nextState.MEM.nop = false;

        if (branch_taken) {
            state.IF.nop = true;
            state.ID.nop = true;
        }
    }

    bool checkHazards() {
        if (!state.ID.nop) {
            string instr = state.ID.Instr.to_string();
            bitset<7> opcode(instr.substr(25, 7));
            bitset<5> rs1(instr.substr(12, 5));
            bitset<5> rs2(instr.substr(7, 5));
            bitset<5> rd(instr.substr(20, 5));

            if (!state.EX.nop && state.EX.rd_mem) {
                if ((rs1 != 0 && rs1 == state.EX.Wrt_reg_addr) || 
                    (rs2 != 0 && rs2 == state.EX.Wrt_reg_addr)) {
                    cout << "Load-use hazard detected - stalling pipeline" << endl;
                    cout << "Load target: R" << state.EX.Wrt_reg_addr.to_ulong() << endl;
                    cout << "Next instruction needs: R" << rs1.to_ulong() 
                        << " or R" << rs2.to_ulong() << endl;
                    
                    nextState.IF = state.IF;
                    nextState.ID = state.ID;
                    nextState.EX.nop = true;
                    nextState.IF.nop = true;
                    nextState.ID.nop = true;
                    
                    stalls++;
                    return true;
                }
            }

            if (!state.EX.nop && state.EX.wrt_enable && rd != 0) {
                if (rd == state.EX.Wrt_reg_addr) {
                    cout << "WAW hazard detected - Register R" << rd.to_ulong() << endl;
                    cout << "Current instruction in EX writing to R" << state.EX.Wrt_reg_addr.to_ulong() << endl;
                    
                    nextState.IF = state.IF;
                    nextState.ID = state.ID;
                    nextState.EX.nop = true;
                    nextState.IF.nop = true;
                    nextState.ID.nop = true;
                    
                    stalls++;
                    return true;
                }
            }

            if (!state.EX.nop && state.EX.wrt_enable) {
                if ((rs1 != 0 && rs1 == state.EX.Wrt_reg_addr) || 
                    (rs2 != 0 && rs2 == state.EX.Wrt_reg_addr && !state.EX.is_I_type)) {
                    cout << "RAW hazard detected" << endl;
                    cout << "Instruction needs R" << rs1.to_ulong() 
                        << " or R" << rs2.to_ulong() << endl;
                    cout << "Value still being computed in EX stage" << endl;
                    
                    nextState.IF = state.IF;
                    nextState.ID = state.ID;
                    nextState.EX.nop = true;
                    nextState.IF.nop = true;
                    nextState.ID.nop = true;
                    
                    stalls++;
                    return true;
                }
            }

            if (isStore(opcode)) {
                if (!state.EX.nop && state.EX.rd_mem) {
                    if ((rs1 != 0 && rs1 == state.EX.Wrt_reg_addr) || 
                        (rs2 != 0 && rs2 == state.EX.Wrt_reg_addr)) {
                        cout << "Store after load hazard detected" << endl;
                        cout << "Store instruction waiting for load to complete" << endl;
                        
                        nextState.IF = state.IF;
                        nextState.ID = state.ID;
                        nextState.EX.nop = true;
                        nextState.IF.nop = true;
                        nextState.ID.nop = true;
                        
                        stalls++;
                        return true;
                    }
                }
            }
        }
        return false;
    }

    void memory() {
            if (state.MEM.nop) {
                nextState.WB.nop = true;
                return;
            }  
            cout << "\nMEM Stage - Cycle " << cycle << endl;
            
            bitset<32> addr = state.MEM.ALUresult;
            unsigned long aligned_addr = addr.to_ulong();  
            if (state.MEM.rd_mem) {
                cout << "Reading from memory address: 0x" << hex << addr.to_ulong() << dec << endl;
                nextState.WB.Wrt_data = ext_dmem.readDataMem(addr);
                nextState.WB.wrt_enable = true;
            } 
            else if (state.MEM.wrt_mem) {
                cout << "Writing to memory address: 0x" << hex << addr.to_ulong() << endl;
                cout << "Store data value: 0x" << hex << state.MEM.Store_data.to_ulong() << dec << endl;
                ext_dmem.writeDataMem(addr, state.MEM.Store_data);
                nextState.WB.wrt_enable = false;
            } 
            else {
                nextState.WB.Wrt_data = state.MEM.ALUresult;
                nextState.WB.wrt_enable = state.MEM.wrt_enable;
            }

            nextState.WB.nop = false;
            nextState.WB.Wrt_reg_addr = state.MEM.Wrt_reg_addr;
            nextState.WB.Rs = state.MEM.Rs;
            nextState.WB.Rt = state.MEM.Rt;
        } 


    void updateForwarding(bitset<32>& alu_in1, bitset<32>& alu_in2) {
        if (state.MEM.wrt_enable && !state.MEM.nop && state.MEM.Wrt_reg_addr != 0) {
            if (state.MEM.Wrt_reg_addr == state.EX.Rs) {
                alu_in1 = state.MEM.ALUresult;
                cout << "Forwarding MEM->EX (RS1)" << endl;
            }
            if (state.MEM.Wrt_reg_addr == state.EX.Rt && !state.EX.is_I_type) {
                alu_in2 = state.MEM.ALUresult;
                cout << "Forwarding MEM->EX (RS2)" << endl;
            }
        }

        
        if (state.WB.wrt_enable && !state.WB.nop && state.WB.Wrt_reg_addr != 0) {
            if (state.WB.Wrt_reg_addr == state.EX.Rs && 
                !(state.MEM.wrt_enable && !state.MEM.nop && 
                state.MEM.Wrt_reg_addr == state.EX.Rs)) {
                alu_in1 = state.WB.Wrt_data;
                cout << "Forwarding WB->EX (RS1)" << endl;
            }
            if (state.WB.Wrt_reg_addr == state.EX.Rt && !state.EX.is_I_type && 
                !(state.MEM.wrt_enable && !state.MEM.nop && 
                state.MEM.Wrt_reg_addr == state.EX.Rt)) {
                alu_in2 = state.WB.Wrt_data;
                cout << "Forwarding WB->EX (RS2)" << endl;
            }
        }
    }
    void writeBack() {
        if (!state.WB.nop) {
            cout << "\nWB Stage - Cycle " << cycle << endl;
            
            if (state.WB.wrt_enable && state.WB.Wrt_reg_addr != 0) {
                myRF.writeRF(state.WB.Wrt_reg_addr, state.WB.Wrt_data);
                cout << "Write to R" << state.WB.Wrt_reg_addr.to_ulong() 
                    << " = 0x" << hex << state.WB.Wrt_data.to_ulong() << dec << endl;
            }
            
            total_instructions++;
            cout << "Completed instruction " << total_instructions << " at cycle " << cycle << endl;
        }
        nextState.WB.nop = state.MEM.nop;  
    }
    void printState(stateStruct state, int cycle) {
        ofstream printstate;
        if (cycle == 0)
            printstate.open(opFilePath, std::ios_base::trunc);
        else 
            printstate.open(opFilePath, std::ios_base::app);

        if (printstate.is_open()) {
            printstate << "----------------------------------------------------------------------" << endl;
            printstate << "State after executing cycle: " << cycle << endl;
            
            printstate << "IF.nop: " << (state.IF.nop ? "True" : "False") << endl;
            printstate << "IF.PC: " << state.IF.PC.to_ulong() << endl;
            
            printstate << "ID.nop: " << (state.ID.nop ? "True" : "False") << endl;
            printstate << "ID.Instr: " << state.ID.Instr << endl;
            
            printstate << "EX.nop: " << (state.EX.nop ? "True" : "False") << endl;
            
            if (state.EX.nop) {
                printstate << "EX.instr: " << endl;
            } else {
                printstate << "EX.instr: " << state.EX.instr << endl;
            }
            
            printstate << "EX.Read_data1: " << setw(32) << setfill('0') << state.EX.Read_data1 << endl;
            printstate << "EX.Read_data2: " << setw(32) << setfill('0') << state.EX.Read_data2 << endl;
            
            if (cycle == 0) {
                printstate << "EX.Imm: " << string(32, '0') << endl;
            } else {
                string imm_str = state.EX.Imm.to_string();
                printstate << "EX.Imm: " << string(20, imm_str[0]) + imm_str << endl;
            }

            printstate << "EX.Rs: " << setfill('0') << setw(5) << state.EX.Rs.to_string() << endl;
            printstate << "EX.Rt: " << setfill('0') << setw(5) << state.EX.Rt.to_string() << endl;
            
        if (state.EX.nop || !state.EX.wrt_enable) {
            printstate << "EX.Wrt_reg_addr: 000000" << endl;
        } else {
            printstate << "EX.Wrt_reg_addr: " << setfill('0') << setw(5) 
                    << state.EX.Wrt_reg_addr.to_string() << endl;
        }
            
            printstate << "EX.is_I_type: " << state.EX.is_I_type << endl;
            printstate << "EX.rd_mem: " << state.EX.rd_mem << endl;
            printstate << "EX.wrt_mem: " << state.EX.wrt_mem << endl;
            printstate << "EX.alu_op: " << getAluOpCode(state.EX.alu_op) << endl;
            printstate << "EX.wrt_enable: " << state.EX.wrt_enable << endl;
            
            printstate << "MEM.nop: " << (state.MEM.nop ? "True" : "False") << endl;
            printstate << "MEM.ALUresult: " << setfill('0') << setw(32) 
                    << state.MEM.ALUresult << endl;
            printstate << "MEM.Store_data: " << setfill('0') << setw(32) 
                    << state.MEM.Store_data << endl;
            printstate << "MEM.Rs: " << setfill('0') << setw(5) << state.MEM.Rs << endl;
            printstate << "MEM.Rt: " << setfill('0') << setw(5) << state.MEM.Rt << endl;
            
            if (state.MEM.nop || !state.MEM.wrt_enable) {
                printstate << "MEM.Wrt_reg_addr: " << "000000" << endl;
            } else {
                printstate << "MEM.Wrt_reg_addr: " << setfill('0') << setw(5) 
                        << state.MEM.Wrt_reg_addr << endl;
            }
            
            printstate << "MEM.rd_mem: " << state.MEM.rd_mem << endl;
            printstate << "MEM.wrt_mem: " << state.MEM.wrt_mem << endl;
            printstate << "MEM.wrt_enable: " << state.MEM.wrt_enable << endl;
            
            printstate << "WB.nop: " << (state.WB.nop ? "True" : "False") << endl;
            printstate << "WB.Wrt_data: " << setw(32) << setfill('0') << state.WB.Wrt_data << endl;
            printstate << "WB.Rs: " << setfill('0') << setw(5) << state.WB.Rs << endl;
            printstate << "WB.Rt: " << setfill('0') << setw(5) << state.WB.Rt << endl;
            
            if (state.WB.nop || !state.WB.wrt_enable) {
                printstate << "WB.Wrt_reg_addr: " << "000000" << endl;
            } else {
                printstate << "WB.Wrt_reg_addr: " << setw(5) << setfill('0') << state.WB.Wrt_reg_addr << endl;
            }
            
            printstate << "WB.wrt_enable: " << state.WB.wrt_enable << endl;
        }
        else {
            cout << "Unable to open FS StateResult output file." << endl;
        }
        printstate.close();
    }

    float getCPI() {
        if (total_instructions == 0) return 0;
            return (float)(cycle + stalls) / total_instructions;   
    }
};

void outputPerformance(int cycles, int instructions, string ioDir, string core_type = "Single Stage") {
    ofstream perfFile;
    string perfPath = ioDir + "/Performance.txt";
    perfFile.open(perfPath.c_str(), ios::app);  
    
    if (perfFile.is_open()) {
        perfFile << "Performance of " << (core_type == "Single Stage" ? "Single Stage" : "Five Stage") << ":" << endl;
        perfFile << "#Cycles -> " << cycles << endl;
        perfFile << "#Instructions -> " << instructions << endl;
        float cpi = (float)cycles / instructions;
        float ipc = (float)instructions / cycles;
        perfFile << "CPI -> " << fixed << setprecision(10) << cpi << endl;
        perfFile << "IPC -> " << fixed << setprecision(10) << ipc << endl;
        perfFile << endl;  
        perfFile.close();
    } else {
        cout << "Error: Unable to create performance output file" << endl;
    }
}


class TeeStream : public ofstream {
public:
    TeeStream(const string& filename) : ofstream(filename.c_str(), ios::app) {}
};

class TeeBuf : public streambuf {
private:
    streambuf* cout_buf;
    TeeStream file;
    string str;
public:
    TeeBuf(const string& filename) : 
        file(filename),
        cout_buf(cout.rdbuf()) {}
    
    virtual int overflow(int c) {
        if (c == EOF) return !EOF;
        
        int ret1 = cout_buf->sputc(c);
        int ret2 = file.rdbuf()->sputc(c);
        
        return (ret1 == EOF || ret2 == EOF) ? EOF : c;
    }
};

void setupOutputRedirection(const string& ioDir) {
    string outputPath = ioDir + "/output.txt";
    ofstream output_file(outputPath.c_str(), ios::trunc);
    if (!output_file.is_open()) {
        cerr << "Error: Cannot create output file at: " << outputPath << endl;
        return;
    }
    output_file.close();

    static TeeBuf *tee = new TeeBuf(outputPath);
    cout.rdbuf(tee);
}


int main(int argc, char* argv[]) {
    string ioDir = "";
    if (argc == 1) {
        cout << "Enter path containing the memory files: ";
        cin >> ioDir;
    }
    else if (argc > 2) {
        cout << "Invalid number of arguments. Machine stopped." << endl;
        return -1;
    }
    else {
        ioDir = argv[1];
    }
    
    setupOutputRedirection(ioDir);

    cout << "IO Directory: " << ioDir << endl;

    ofstream perfFile;
    string perfPath = ioDir + "/Performance.txt";
    perfFile.open(perfPath.c_str(), ios::trunc);  
    if (!perfFile.is_open()) {
        cout << "Error: Cannot create performance output file" << endl;
        return -1;
    }
    perfFile.close();
    
    ifstream test_imem(ioDir + "/imem.txt");
    if (!test_imem.is_open()) {
        cout << "Error: Cannot open input file imem.txt in directory: " << ioDir << endl;
        return -1;
    }
    test_imem.close();
    
    ifstream test_dmem(ioDir + "/dmem.txt");
    if (!test_dmem.is_open()) {
        cout << "Error: Cannot open input file dmem.txt in directory: " << ioDir << endl;
        return -1;
    }
    test_dmem.close();

    ofstream test_ss((ioDir + "/StateResult_SS.txt").c_str(), ios::trunc);
    ofstream test_pipe((ioDir + "/StateResult_FS.txt").c_str(), ios::trunc);
    if (!test_ss.is_open() || !test_pipe.is_open()) {
        cout << "Error: Cannot create StateResult output files in directory: " << ioDir << endl;
        return -1;
    }
    test_ss.close();
    test_pipe.close();

    InsMem* imem = new InsMem("Imem", ioDir);
    DataMem* dmem_ss = new DataMem("SS", ioDir);
    DataMem* dmem_pipe = new DataMem("FS", ioDir);

 SingleStageCore SSCore(ioDir, *imem, *dmem_ss);
int ss_cycle = 0;
bool was_just_halted = false;  

while ((!SSCore.halted || was_just_halted) && ss_cycle < 100) {
    cout << "\n=== Single Stage Core Cycle " << ss_cycle << " ===" << endl;
    if (SSCore.halted) {
        was_just_halted = false;  
    } else {
        was_just_halted = true;   
    }
    SSCore.step();
    ss_cycle++;
}

int ss_instructions = SSCore.getInstructionCount();
outputPerformance(ss_cycle, ss_instructions, ioDir, "Single Stage");
dmem_ss->outputDataMem();

PipelinedCore PCore(ioDir, *imem, *dmem_pipe);
    int pipe_cycle = 0;
    
    while ((!PCore.halted || !PCore.isPipelineDrained()) && pipe_cycle < 100) {
        cout << "\n=== Pipelined Core Cycle " << pipe_cycle << " ===" << endl;
        
        if (PCore.halted) {
            cout << "Pipeline draining after HALT..." << endl;
            cout << "Instructions completed: " << PCore.getInstructionCount() << endl;
        }
        
        PCore.step();
        pipe_cycle++;
    }
    
    cout << "Final instruction count: " << PCore.getInstructionCount() << endl;

    int pipe_instructions = PCore.getInstructionCount();
    int total_pipe_cycles = PCore.getCycles();
    outputPerformance(total_pipe_cycles, pipe_instructions, ioDir, "Five Stage");
    dmem_pipe->outputDataMem();

    if (ss_instructions == pipe_instructions) {
        cout << "\nPerformance Comparison:" << endl;
        cout << "Single Stage Cycles: " << ss_cycle << endl;
        cout << "Pipelined Cycles: " << total_pipe_cycles << endl;
        float speedup = (float)ss_cycle / total_pipe_cycles;
        cout << "Speedup: " << fixed << setprecision(2) << speedup << "x" << endl;
    }

    delete imem;
    delete dmem_ss;
    delete dmem_pipe;

    return 0;
}