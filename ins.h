#ifndef __INS_H
#define __INS_H
#include <stdint.h>

// RISBUJ
enum ins_opcode {
	INS_ADD
};

struct rv32_ins {
	enum ins_opcode op;
	uint8_t rs1;
	uint8_t rs2;
	uint8_t rd;
	uint32_t imm;
};
#endif // __INS_H
