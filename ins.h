#ifndef __INS_H
#define __INS_H
#include <stdint.h>
#include "asm.h"
#include "parser.h"

enum rv32_type {
	TYPE_R,
	TYPE_I,
	TYPE_S,
	TYPE_B,
	TYPE_U,
	TYPE_J,
	PSEUDO
};

extern int ins_pass1(assembler *as, parse_entry *ent);
extern int ins_pass2(assembler *as, parse_entry *ent);
#endif // __INS_H
