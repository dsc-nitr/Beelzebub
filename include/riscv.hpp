#ifndef RISCV_H
#define RISCV_H

#include <cstdint>
#include <vector>

const uint32_t MEMORY_SIZE = 64 * 1024;

// Explicit RISC-V Opcode categories
enum Opcodes {
    OP_R_TYPE = 0x33, // ADD, SUB, AND, XOR, OR, SLL, SRL, SRA, SLT, SLTU
    OP_I_TYPE = 0x13, // ADDI, XORI, ORI, ANDI, SLLI, SRLI, SRAI, SLTI, SLTIU
    OP_LOAD   = 0x03, // LW
    OP_STORE  = 0x23, // SW
    OP_BRANCH = 0x63, // BEQ, BNE, BLT, BGE, BLTU, BGEU
    OP_JALR   = 0x67, // JALR
    OP_JAL    = 0x6F, // JAL
    OP_LUI    = 0x37, // LUI
    OP_AUIPC  = 0x17  // AUIPC
};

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