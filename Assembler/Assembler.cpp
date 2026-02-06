#include <iostream>
#include <bitset>
#include <cstdint>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <charconv>
#include <fstream>
#include <sstream>


// map of opcode instructions
const std::unordered_map<std::string_view, uint8_t> opcodes = {
	{"ADD", 0x01},
	{"HALT", 0x3F}
};

// map of registers
const std::unordered_map<std::string_view, uint8_t> registers = {
	{"RD", 0x0}, {"RS1", 0x1}, {"RS2", 0x2}, {"RS3", 0x3},
	{"RS4", 0x4}, {"RS5", 0x5}, {"RS6", 0x6}, {"RS7", 0x7}
};

// split instruction string
std::vector<std::string_view> tokenize(std::string_view line) {
	std::vector<std::string_view> tokens;
	size_t start = 0;
	size_t end = line.find_first_of(" \t");

	while (end != std::string_view::npos) {
		if (end > start) {
			tokens.push_back(line.substr(start, end - start));
		}
		start = line.find_first_not_of(" \t", end);
		end = line.find_first_of(" \t", start);
	}
	if (start < line.size()) {
		tokens.push_back(line.substr(start));
	}

	return tokens;
}

// assemble 16-bit-word for .bin file
uint16_t assemble(std::vector<std::string_view>& tokens) {

	uint16_t word = 0;
	if (tokens.size() == 1) {
		uint8_t opcode = opcodes.at(tokens[0]);

		word = (static_cast<uint16_t>(opcode << 10)) | word;
	}
	else if (tokens.size() == 4) {
		uint8_t opcode = opcodes.at(tokens[0]);

		uint8_t rd = registers.at(tokens[1]);
		uint8_t rs1 = registers.at(tokens[2]);
		uint8_t rs2 = registers.at(tokens[3]);

		word = (static_cast<uint16_t>(opcode << 10)) | word;
		word = (static_cast<uint16_t>(rd << 7)) | word;
		word = (static_cast<uint16_t>(rs1 << 4)) | word;
		word = (static_cast<uint16_t>(rs2 << 1)) | word;
	}

	return word;
}

// fill .bin file
void write_binary(uint16_t& word, std::ofstream& file) {
	if (!file.is_open()) {
		return;
	}

	uint8_t high = (word >> 8) & 0xFF;
	uint8_t low = word & 0xFF;

	file.put(static_cast<char>(high));
	file.put(static_cast<char>(low));

}

// fill .bin file to 2Mbyte
size_t code_size = 0;
size_t DRAM_SIZE = 0x80000;

void fill_binary(std::ofstream& file) {
	size_t filler_size = DRAM_SIZE - code_size;

	std::vector<char> filler(filler_size, 0);

	file.write(filler.data(), filler.size());
}

// read program
std::vector<std::string> instructions;

void read_program(const std::string& program_filename) {
	std::ifstream program(program_filename);

	if (program) std::cout << "program read success" << std::endl;;

	std::string line;
	while (std::getline(program, line)) {

		line = line.substr(0, line.find(";"));									// delete comment from string

		instructions.push_back(line);
	}
}

int main() {
	std::string program_filename = "program.s";

	read_program(program_filename);

	std::cout << "fill dram.bin" << std::endl;
	std::ofstream file("dram.bin", std::ios::out | std::ios::binary);
	for (int i = 0; i < instructions.size(); ++i) {
		std::vector<std::string_view> tokens = tokenize(instructions[i]);		// tokenization (split) of instruction string

		uint16_t instruction = assemble(tokens);								// Assembler to bit instructions
		code_size += sizeof(instruction);

		std::cout << std::bitset<16>(instruction) << std::endl;
		std::cout << std::hex << instruction << std::endl;

		write_binary(instruction, file);										// write to file binary instruction
	}
	fill_binary(file);
	file.close();

	int freez;
	std::cin >> freez;
	return 0;
}