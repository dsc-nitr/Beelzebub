#include "../include/riscv.hpp"
#include <iostream>
#include <iomanip>
#include <string>

// Constructor Definition
CPU::CPU() 
    : pc(0), 
      memory(65536, 0), // Allocates 64KB of RAM and sets all bytes to 0
      regs{}            // Instantly sets all 32 general-purpose registers to 0
{
    // The body remains empty because the initializer list above 
    // handles all hardware initialization states perfectly!
}
// Complete definition for reading a 32-bit word from 8-bit memory arrays
uint32_t CPU::memory_read_word(uint32_t address) {
    
    // 1. Boundary Safety Guard
    if (address + 3 >= memory.size()) {
        std::cerr << "Memory Error: Out of bounds read attempt at 0x" 
                  << std::hex << address << std::dec << "\n";
        return 0; 
    }

    // 2. Little-Endian Byte Stitching Engine
    uint32_t word =  memory[address]         | 
                    (memory[address + 1] << 8)  | 
                    (memory[address + 2] << 16) | 
                    (memory[address + 3] << 24);

    return word;
}
// Complete definition for writing a 32-bit word into 8-bit memory arrays
void CPU::memory_write_word(uint32_t address, uint32_t value) {
    
    // 1. Boundary Safety Guard
    if (address + 3 >= memory.size()) {
        std::cerr << "Memory Error: Out of bounds write attempt at 0x" 
                  << std::hex << address << std::dec << "\n";
        return; 
    }

    // 2. Decomposing and Storing the 4 Bytes (Little-Endian)
    memory[address]     = (value >> 0)  & 0xFF; // Store Byte 0 (lowest bits)
    memory[address + 1] = (value >> 8)  & 0xFF; // Store Byte 1
    memory[address + 2] = (value >> 16) & 0xFF; // Store Byte 2
    memory[address + 3] = (value >> 24) & 0xFF; // Store Byte 3 (highest bits)
}