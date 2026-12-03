#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "ins.h"

#define UNUSED 255

struct ins_def {
	const char mnemonic[8];
	enum rv32_type _type;
	uint8_t opcode;
	uint8_t funct3;
	uint8_t funct7;
	int (*parser)(const char *arg, rv32_ins *ins);
	int (*print_ins)(rv32_ins *ins);
	int (*write_ins)(rv32_ins *ins, FILE *f);
};

static int arg_label(const char *arg, rv32_ins *ins);
static int arg_fence(const char *arg, rv32_ins *ins);
static int arg_shift_imm(const char *arg, rv32_ins *ins);

static const struct ins_def ins_table[] = {
	{"lui", TYPE_U, 0x37},
	{"auipc", TYPE_U, 0x17},
	// jump
	{"jal", TYPE_J, 0x6F, UNUSED, UNUSED, arg_label},
	{"jalr", TYPE_I, 0x67, 0},
	// branch
	{"beq", TYPE_B, 0x63, 0},
	{"bne", TYPE_B, 0x63, 1},
	{"blt", TYPE_B, 0x63, 4},
	{"bge", TYPE_B, 0x63, 5},
	{"bltu", TYPE_B, 0x63, 6},
	{"bgeu", TYPE_B, 0x63, 7},
	// load
	{"lb", TYPE_I, 0x03, 0, UNUSED, arg_label},
	{"lh", TYPE_I, 0x03, 1, UNUSED, arg_label},
	{"lw", TYPE_I, 0x03, 2, UNUSED, arg_label},
	{"lbu", TYPE_I, 0x03, 4, UNUSED, arg_label},
	{"lhu", TYPE_I, 0x03, 5, UNUSED, arg_label},
	// store
	{"sb", TYPE_S, 0x23, 0, UNUSED, arg_label},
	{"sh", TYPE_S, 0x23, 1, UNUSED, arg_label},
	{"sw", TYPE_S, 0x23, 2, UNUSED, arg_label},
	// immediate arithmetic
	{"addi", TYPE_I, 0x13, 0},
	{"slti", TYPE_I, 0x13, 2},
	{"sltiu", TYPE_I, 0x13, 3},
	{"xori", TYPE_I, 0x13, 4},
	{"ori", TYPE_I, 0x13, 6},
	{"andi", TYPE_I, 0x13, 7},
	// shift immediate
	{"slli", TYPE_I, 0x13, 1, 0, arg_shift_imm},
	{"srli", TYPE_I, 0x13, 5, 0, arg_shift_imm},
	{"srai", TYPE_I, 0x13, 5, 0x20, arg_shift_imm},

	{"add", TYPE_R, 0x33, 0, 0},
	{"sub", TYPE_R, 0x33, 0, 0x20},
	{"sll", TYPE_R, 0x33, 1, 0},
	{"slt", TYPE_R, 0x33, 2, 0},
	{"sltu", TYPE_R, 0x33, 3, 0},
	{"xor", TYPE_R, 0x33, 4, 0},
	{"srl", TYPE_R, 0x33, 5, 0},
	{"sra", TYPE_R, 0x33, 5, 0x20},
	{"or", TYPE_R, 0x33, 6, 0},
	{"and", TYPE_R, 0x33, 7, 0},

	{"ecall", TYPE_I},
	{"ebreak", TYPE_I},
	{"fence", TYPE_I, 0x0F, 0, UNUSED, arg_fence},

	// pseudo instrunctions
	{"nop", OTHER, UNUSED, UNUSED, UNUSED},
	{"li", OTHER, UNUSED, UNUSED, UNUSED, arg_label},
	{"la", OTHER, UNUSED, UNUSED, UNUSED, arg_label},
};
#define N_INS (sizeof(ins_table) / sizeof(struct ins_def))

static const struct ins_def *find_ins(const char *nmem)
{
	for (int i = 0; i < N_INS; i++)
		if (!strcmp(ins_table[i].mnemonic, nmem))
			return ins_table + i;
	errno = EINVAL;
	return NULL;
}

static int arg_label(const char *arg, rv32_ins *ins)
{
	return 0;
}

static int arg_fence(const char *arg, rv32_ins *ins)
{
	return 0;
}

static int arg_shift_imm(const char *arg, rv32_ins *ins)
{
	return 0;
}

int parse_ins(const char *mnem, const char *arg, rv32_ins *tbl)
{
	const struct ins_def *ins;

	if (!(ins = find_ins(mnem)))
		return -1;

	switch (ins->_type) {
		case TYPE_R:
			break;
		default:
			break;
	}

	return 0;
}
