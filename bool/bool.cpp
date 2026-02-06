#include <stdint.h>
#include <bitset>
#include <iostream>
#include <fstream>

uint16_t gpr[0b1000];                                   // general purpose register, rd register 0b000 (But you can use another)
uint8_t cache[0x1000];                                  // address - byte box, command cache 0x000 - 0x800
uint16_t pc = 0x000;                                    // program counter
uint16_t ir;                                            // instruction register (1 word)

uint8_t dtc_bus(std::ifstream& file) {                     // dram to cache bus
    uint8_t byte;

    file.read(reinterpret_cast<char*>(&byte), 1);

    return byte;
}



int main()
{
    std::ifstream dram("..\\Assembler\\dram.bin", std::ios::binary);  // start dram reading

    std::cout << "Start process" << std::endl;

    //first instruction for test
    gpr[0b111] = 0b1101010111110011;                        // rs1 
    gpr[0b110] = 0b0010010100001110;                        // rs2
    cache[0x000] = dtc_bus(dram);                           // high byte of instruction word
    cache[0x001] = dtc_bus(dram);                           //  low byte of instruction word
    cache[0x002] = dtc_bus(dram);
    cache[0x003] = dtc_bus(dram);

    //start main program
    bool flag = true;
    while (flag) {

        //instruction fetch
        ir = (cache[pc] << 8) | cache[pc+1];
        pc += 0x002;

        std::cout << std::bitset<16>(ir) << std::endl;
        std::cout << std::hex << ir << std::endl;

        // instruction decode
        uint16_t opcode = (ir >> 10) & 0b111111;            // 15-10 opcode bits 
        uint8_t rd_address = (ir >> 7) & 0b111;             // 9-7 rd_address bit
        uint8_t rs1_address = (ir >> 4) & 0b111;            // 6-4 rs1_address bit
        uint8_t rs2_address = (ir >> 1) & 0b111;            // 3-1 rs2_address bit
                                                            // instruction structure: opcode - rd - rs1 - rs2 (or immediance) - sero_bit is instruction bit (optional)

        // instruction execute
        switch (opcode) {

        //HALT
        case 0x3F:
            flag = false;
            break;

        //ADD
        case 0x01:
            gpr[rd_address] = gpr[rs1_address] + gpr[rs2_address];
            break;
        }
    }

    std::cout << std::dec;
    std::cout << std::bitset<16>(gpr[0b111]) << " eq " << static_cast<int>(gpr[0b111]) << std::endl;
    std::cout << std::bitset<16>(gpr[0b110]) << " eq " << static_cast<int>(gpr[0b110]) << std::endl;
    std::cout << std::bitset<16>(gpr[0b000]) << " eq " << static_cast<int>(gpr[0b000]) << std::endl;

    int freez;
    std::cin >> freez;
    return 0;
}