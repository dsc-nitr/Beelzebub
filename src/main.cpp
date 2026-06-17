#include "riscv.hpp"
#include <iostream>

int main() {
    std::cout << "==================================================\n";
    std::cout << "    RISC-V CPU SIMULATOR STEP-BY-STEP\n";
    std::cout << "==================================================\n";

    CPU cpu;

    // 1. The senior's binary program array
    uint32_t program[] = {
        0x20802283, // lw x5, 520(x0)
        0x20402303, // lw x6, 516(x0)
        0x006283B3, // add x7, x5, x6
        0x00000863, // beq x0, x0, 16
        0x005383B3, // add x7, x7, x5
        0x406282B3, // sub x5, x5, x6
        0xFF5FF06F, // jal x0, -12
        0x20702023, // sw x7, 512(x0)
        0x00000000  // Halt condition signature
    };
    int num_instructions = sizeof(program) / sizeof(program[0]);

    // 2. Load instructions into virtual memory space starting at address 0x00
    for (int i = 0; i < num_instructions; i++) {
        cpu.memory_write_word(i * 4, program[i]);
    }

    // 3. Write data values into expected memory allocations 
    cpu.memory_write_word(520, 5); // Target value for register x5
    cpu.memory_write_word(516, 1); // Target value for register x6

    std::cout << "Program instructions and initial memory values loaded successfully.\n";
    std::cout << "Starting simulation execution clock...\n";

    // 4. Execution core runtime loop block
    int steps = 0;
    
    while(cpu.cpu_step() == 1)
{
    steps++;

    if(steps > 10)
    {
        std::cout << "\n[ALERT] Safety Guard Triggered.\n";
        break;
    }
}

    // 5. Verification checks matching your senior's output rules
    uint32_t final_sum = cpu.memory_read_word(512); // Reads back stored result from 0x200
    
    std::cout << "\nExecution stopped after " << steps << " simulation steps.\n";
    std::cout << "Final sum result found at memory address 512 (0x200): " << std::dec << final_sum << "\n";
    
    if (final_sum == 6) {
        std::cout << "STATUS: PASS\n";
    } else {
        std::cout << "STATUS: FAIL (Expected: 6, Got: " << final_sum << ")\n";
    }

    return 0;
}