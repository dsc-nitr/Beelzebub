#ifndef RISCV_H
#define RISCV_H

#include <cstdint>
#include <vector>

const uint32_t MEMORY_SIZE = 64 * 1024;

struct DecodedInstruction {
    uint32_t raw;       
    uint8_t opcode;     
    uint8_t rd;         
    uint8_t funct3;     
    uint8_t rs1;        
    uint8_t rs2;        
    uint8_t funct7;     
    int32_t imm;        
};

class CPU {
private:
    uint32_t regs[32];           
    uint32_t pc;                 
    std::vector<uint8_t> memory; 

public:
    CPU();                       
    void cpu_print_state() const; 
    
    uint32_t memory_read_word(uint32_t address);
    void memory_write_word(uint32_t address, uint32_t value);
    DecodedInstruction decode_instruction(uint32_t raw);
    int cpu_step();
};

#endif // RISCV_H