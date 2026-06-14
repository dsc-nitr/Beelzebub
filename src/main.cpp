#include "riscv.hpp"
#include <iostream>

int main() {
    // std::endl forces the terminal to show the text instantly!
    std::cout << "=======================================" << std::endl;
    std::cout << "     RISC-V MEMORY READ/WRITE TEST     " << std::endl;
    std::cout << "=======================================" << std::endl;

    CPU cpu;

    uint32_t test_address = 0x1000;
    uint32_t value_to_write = 0xDEADBEEF;

    // Fixed the multi-line statement onto clean, individual streams
    std::cout << "Writing value: 0x" << std::hex << value_to_write << std::endl;
    std::cout << "Target address: 0x" << std::hex << test_address << std::endl;

    cpu.memory_write_word(test_address, value_to_write);

    std::cout << "Reading back data..." << std::endl;
    uint32_t read_value = cpu.memory_read_word(test_address);

    std::cout << "=======================================" << std::endl;
    std::cout << "VERIFICATION RESULTS:" << std::endl;
    std::cout << "Value Written: 0x" << std::hex << value_to_write << std::endl;
    std::cout << "Value Read:    0x" << std::hex << read_value << std::endl;
    std::cout << "=======================================" << std::endl;

    if (read_value == value_to_write) {
        std::cout << "Status: PASS (Memory functions work perfectly!)" << std::endl;
    } else {
        std::cout << "Status: FAIL (Data mismatch detected.)" << std::endl;
    }

    return 0;
}