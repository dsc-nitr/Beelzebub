#include "riscv.hpp"
#include <iostream>
#include <iomanip>
#include <string>

// ============================================================================
// CONSTRUCTOR & MEMORY MANAGEMENT
// ============================================================================

// FIX: Use a C++ initializer list to properly allocate the 64KB vector buffer.
CPU::CPU() : pc(0), memory(64 * 1024, 0) {
    for (int i = 0; i < 32; i++) {
        regs[i] = 0;
    }
}

uint32_t CPU::memory_read_word(uint32_t address) {
    if (address + 3 >= memory.size()) {
        std::cerr << "Memory Error: Out-of-bounds read at 0x" 
                  << std::hex << address << std::dec << "\n";
        return 0;
    }
    // Reconstruct 32-bit word from bytes (Little-Endian)
    uint32_t b0 = memory[address];
    uint32_t b1 = memory[address + 1];
    uint32_t b2 = memory[address + 2];
    uint32_t b3 = memory[address + 3];
    return b0 | (b1 << 8) | (b2 << 16) | (b3 << 24);
}

void CPU::memory_write_word(uint32_t address, uint32_t value) {
    if (address + 3 >= memory.size()) {
        std::cerr << "Memory Error: Out-of-bounds write at 0x" 
                  << std::hex << address << std::dec << "\n";
        return;
    }
    // Deconstruct 32-bit word into bytes (Little-Endian)
    memory[address]     = value & 0xFF;
    memory[address + 1] = (value >> 8) & 0xFF;
    memory[address + 2] = (value >> 16) & 0xFF;
    memory[address + 3] = (value >> 24) & 0xFF;
}

// ============================================================================
// STEP 1: INSTRUCTION DECODER (WITH SIGN-EXTENSION FIXES)
// ============================================================================

DecodedInstruction CPU::decode_instruction(uint32_t raw) {
    DecodedInstruction test;
    test.raw = raw;

    // Extract core fields
    test.opcode = raw & 0x7F;
    test.rd     = (raw >> 7) & 0x1F;
    test.funct3 = (raw >> 12) & 0x07;
    std::cout
    << "[DECODE] raw=0x"
    << std::hex << raw
    << " funct3="
    << std::dec << (int)test.funct3
    << "\n";
    test.rs1    = (raw >> 15) & 0x1F;
    test.rs2    = (raw >> 20) & 0x1F;
    test.funct7 = (raw >> 25) & 0x7F;
    test.imm    = 0;

    switch (test.opcode) {
        case OP_I_TYPE:
        case OP_LOAD:
        case OP_JALR:
            // I-Type: standard 12-bit signed immediate
            test.imm = static_cast<int32_t>(raw) >> 20;
            break;

        case OP_STORE:
            {
                // S-Type: split across bits 31:25 and 11:7
                int32_t imm11_5 = (raw >> 25) & 0x7F;
                int32_t imm4_0  = (raw >> 7) & 0x1F;
                int32_t combined = (imm11_5 << 5) | imm4_0;
                test.imm = (combined << 20) >> 20; // Sign-extend from bit 11
                std::cout << "[STORE PARTS] imm11_5="
                          << imm11_5
                          << " imm4_0="
                          << imm4_0
                          << "\n";
            }
            break;

        case OP_BRANCH:
            {
                // B-Type: Scrambled bit-mapping
                int32_t bit12   = (raw >> 31) & 0x1;
                int32_t bit11   = (raw >> 7)  & 0x1;
                int32_t bit10_5 = (raw >> 25) & 0x3F;
                int32_t bit4_1  = (raw >> 8)  & 0xF;
                
                // Construct the exact 13-bit signed value (bit 0 is always 0)
                int32_t combined = (bit12 << 12) | (bit11 << 11) | (bit10_5 << 5) | (bit4_1 << 1);
                
                // Sign-extend to full 32-bit signed integer from bit 12
                test.imm = (combined << 19) >> 19;
            }
            break;

        case OP_JAL:
            {
                // J-Type: Scrambled bit-mapping
                int32_t bit20    = (raw >> 31) & 0x1;
                int32_t bit19_12 = (raw >> 12) & 0xFF;
                int32_t bit11    = (raw >> 20) & 0x1;
                int32_t bit10_1  = (raw >> 21) & 0x3FF;
                
                // Construct the 21-bit signed value (bit 0 is always 0)
                int32_t combined = (bit20 << 20) | (bit19_12 << 12) | (bit11 << 11) | (bit10_1 << 1);
                
                // Sign-extend to full 32-bit signed integer from bit 20
                test.imm = (combined << 11) >> 11;
            }
            break;

        case OP_LUI:
        case OP_AUIPC:
            test.imm = raw & 0xFFFFF000;
            break;

        default:
            break;
    }

    return test;
}

// ============================================================================
// STEPS 2, 3 & 4: EXECUTION CORE ENGINE
// ============================================================================
int CPU::cpu_step() {
    // STEP 2: Fetch Instruction
    uint32_t raw = memory_read_word(pc);
    std::cout
    << "\nPC=0x" << std::hex << pc
    << " RAW=0x" << raw
    << std::dec << "\n";

    // FIX: Halt condition. Return 0 if instruction is empty to break execution loop safely
    if (raw == 0) {
        return 0;
    }

    // Decode instruction fields
    DecodedInstruction inst = decode_instruction(raw);
   std::cout
    << "[OPCODE DEBUG] opcode="
    << std::hex << (int)inst.opcode
    << std::dec
    << "\n";
    uint32_t next_pc = pc + 4; // Default linear execution fallback path

    // STEP 3: Execution Matrix
    switch (inst.opcode) {
        case OP_R_TYPE:
            if (inst.funct3 == 0x0) {
                if (inst.funct7 == 0x00)      regs[inst.rd] = regs[inst.rs1] + regs[inst.rs2]; // ADD
                else if (inst.funct7 == 0x20) regs[inst.rd] = regs[inst.rs1] - regs[inst.rs2]; // SUB
            } else if (inst.funct3 == 0x7) {
                regs[inst.rd] = regs[inst.rs1] & regs[inst.rs2]; // AND
            } else if (inst.funct3 == 0x6) {
                regs[inst.rd] = regs[inst.rs1] | regs[inst.rs2]; // OR
            }
            break;

        case OP_I_TYPE:
            if (inst.funct3 == 0x0) {
                regs[inst.rd] = regs[inst.rs1] + inst.imm; // ADDI
            } else if (inst.funct3 == 0x7) {
                regs[inst.rd] = regs[inst.rs1] & inst.imm; // ANDI
            }
            break;

       case OP_LOAD:
            if (inst.funct3 == 0x2) { // LW (Load Word)
                regs[inst.rd] = memory_read_word(regs[inst.rs1] + inst.imm);
            }
            break;

        case OP_STORE:
    if (inst.funct3 == 0x2) {

        std::cout
            << "[STORE] addr="
            << (regs[inst.rs1] + inst.imm)
            << " value="
            << regs[inst.rs2]
            << "\n";

        memory_write_word(regs[inst.rs1] + inst.imm,
                          regs[inst.rs2]);
    }
    break;

        case OP_BRANCH:
        std::cout << "[BRANCH]"
          << " funct3=" << std::hex << (int)inst.funct3
          << " rs1=" << (int)inst.rs1
          << " rs2=" << (int)inst.rs2
          << " val1=" << regs[inst.rs1]
          << " val2=" << regs[inst.rs2]
          << std::dec
          << "\n";
{
    bool branch_taken = false;

    switch(inst.funct3)
    {
        case 0x0: // BEQ
            branch_taken =
                (regs[inst.rs1] == regs[inst.rs2]);
            break;

        case 0x1: // BNE
            branch_taken =
                (regs[inst.rs1] != regs[inst.rs2]);
            break;

        case 0x4: // BLT
            branch_taken =
                ((int32_t)regs[inst.rs1] <
                 (int32_t)regs[inst.rs2]);
            break;

        case 0x5: // BGE
            branch_taken =
                ((int32_t)regs[inst.rs1] >=
                 (int32_t)regs[inst.rs2]);
            break;
    }
    std::cout
    << "[BRANCH DEBUG] "
    << "funct3=" << (int)inst.funct3
    << " rs1=" << (int)inst.rs1
    << " rs2=" << (int)inst.rs2
    << " val1=" << regs[inst.rs1]
    << " val2=" << regs[inst.rs2]
    << " taken=" << branch_taken
 << "\n";

    if(branch_taken)
    {
     next_pc = pc + inst.imm;
    }
}
        break;
        case OP_JAL:
         {
            std::cout << "[JAL] PC=" << pc
              << " IMM=" << inst.imm
              << " TARGET=" << (pc + inst.imm)
              << "\n";

             regs[inst.rd] = pc + 4;
             next_pc = pc + inst.imm;
        }
        break;

        default:
            std::cerr << "Unknown Instruction: 0x" << std::hex << raw << std::dec << "\n";
            return 0; // Terminate execution on illegal instructions
    }

    std::cout
    << "x5=" << std::hex << regs[5]
    << " x6=" << regs[6]
    << " x7=" << regs[7]
    << std::dec
    << "\n";
    // STEP 4: Enforce Physical Hardware Constraints
    regs[0] = 0; // x0 register hardwired grounded connection lock to 0
    std::cout << "PC=" << pc
          << " OPCODE=0x" << std::hex << inst.opcode
          << " IMM=" << std::dec << inst.imm
          << " NEXT_PC=" << next_pc
          << "\n";
    pc = next_pc;
    

    return 1; // Return 1 to indicate a successful clock cycle tick execution
}

// ============================================================================
// STEP 5: VISUAL REGISTER STATE PRINTER
// ============================================================================
void CPU::cpu_print_state() const {
    static const std::string abi_names[32] = {
        "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
        "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
        "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
        "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"
    };

    std::cout << "\n===== CPU Register State =====\n";
    std::cout << "PC: 0x" << std::hex << std::setw(8) << std::setfill('0') << pc << "\n";
    
    for (int i = 0; i < 32; i += 4) {
        for (int j = 0; j < 4; ++j) {
            int reg_idx = i + j;
            std::cout << "x" << std::dec << std::setw(2) << std::setfill(' ') << reg_idx 
                      << " (" << std::left << std::setw(4) << abi_names[reg_idx] << ") = 0x" 
                      << std::right << std::hex << std::setw(8) << std::setfill('0') << regs[reg_idx];
            if (j < 3) std::cout << " | ";
        }
        std::cout << "\n";
    }
    std::cout << "======================================\n";
}