#include <iostream>
#include <bitset>
#include <cstdint>
#include <fstream>
#include <sstream>

uint16_t gpr[0b1000];
uint8_t cache[0x100][0x10];
uint16_t pc = 0x000;
uint16_t ir;

std::ifstream dram("..\\Assembler\\dram.bin", std::ios::binary);

// dram to cache bus. Burst read
void dtc_bus(uint8_t& slot_address) {

	for (int offset = 0; offset < 0x10; ++offset) {
		uint8_t byte = 0;
		dram.read(reinterpret_cast<char*>(&byte), 1);

		cache[slot_address][offset] = byte;
	}
}
// метод занимается переносом слота из файла .bin в слот кэша. Теперь нужен метод, который воспользуется этим методом - код контроллера. 
// контроллер должен просмотреть массив тэгов - Hit - перенос слова со смещением в слоте в регистр gpr. адреса слота в кэше и адреса в тэгах совпадают
// если не нашли искомого адреса в тэгах - Miss - обращаемся к слоту в .bin файле (seekq(address, std::ios::beg)) и переносим его в кэш.
// адрес слота записываем массив тэгов.
// LOAD RD RS1 offset -> RS1 -> dram_slot_addres

// memory controller.
uint16_t dram_address_tag[0x100];
uint16_t tag_age[0x100];
bool tag_is_valid[0x100] = { false };
uint16_t global_time = 0;
uint16_t last_hit_index = 0;

void memory_controller(uint8_t& gpr_address, uint16_t& dram_slot_address, uint8_t& offset) {
	global_time++;
	for (int cache_slot_address = 0; cache_slot_address < 0x100; ++cache_slot_address) {
		//Hit
		if (dram_address_tag[cache_slot_address] == dram_slot_address) {
			gpr[gpr_address] = cache[cache_slot_address][offset] << 4;
			gpr[gpr_address] = cache[cache_slot_address][offset + 1] | gpr[gpr_address];

			tag_age[cache_slot_address] = global_time;
			last_hit_index = cache_slot_address;
		}
		// Miss
		else {
			uint8_t victim_idx = -1;
			uint32_t dram_byte_address = dram_slot_address << 4;
			dram.seekg(dram_byte_address, std::ios::beg);
			if (dram_slot_address < 0x8000) {
				// seek free slot in cache
				for (int cache_slot_address = 0; cache_slot_address < 0x80; cache_slot_address++) {
					if (!tag_is_valid[cache_slot_address]) {
						victim_idx = cache_slot_address;
						break;
					}
				}
				// if all slots fill
				if (victim_idx == -1) {
					uint16_t min_age = 0xFFFF;
					for (int cache_slot_address = 0; cache_slot_address < 0x80; cache_slot_address++) {
						if (tag_age[cache_slot_address] < min_age) {
							min_age = tag_age[cache_slot_address];
							victim_idx = cache_slot_address;
						}
					}
				}

				dtc_bus(victim_idx);
				dram_address_tag[victim_idx] = dram_slot_address;
				tag_age[victim_idx] = global_time;
				memory_controller(gpr_address, dram_slot_address, offset);
			}
		}
	}
}