#ifndef __INS_H
#define __INS_H
#include <stdint.h>

enum rv32_type {
	TYPE_R,
	TYPE_I,
	TYPE_S,
	TYPE_B,
	TYPE_U,
	TYPE_J,
	OTHER
};

struct ins_def;
typedef struct rv32_ins {
	struct ins_def *def;
	uint8_t rs1;
	uint8_t rs2; // shamt
	uint8_t rd;
	uint32_t imm;
	char *symbol;
} rv32_ins;

extern int parse_ins(const char *mnem, const char *arg, rv32_ins *tbl);
#endif // __INS_H
