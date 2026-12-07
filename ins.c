#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "ins.h"
#include "dlist.h"
#include "regmap.h"

#define UNUSED 255
#define SKIP_HANDLER (-2)
#define ARG_MISMATCH (-3)

#define RD_SHIFT 7
#define RS1_SHIFT 15
#define RS2_SHIFT 20
#define FUNCT3_SHIFT 12
#define FUNCT7_SHIFT 25

#define OPCODE_MASK (0x7FU)
#define RD_MASK (0x1FU << 7)
#define RS1_MASK (0x1FU << 15)
#define RS2_MASK (0x1FU << 20)
#define FUNCT3_MASK (0x7U << 12)
#define FUNCT7_MASK (0x7FU << 25)

static inline uint32_t imm_i(uint32_t imm)
{
	return (imm << 20) & 0xFFF00000UL;
}

static inline uint32_t imm_s(uint32_t imm)
{
	return ((imm >> 5) & (0x7F)) << 25 | (imm & 0x1F) << 7;
}

static inline uint32_t imm_b(uint32_t imm)
{
	// 12   -> 31
	// 10:5 -> 30:25
	// 4:1  -> 11:8
	// 11   -> 7
	return (imm & 0x1000) << 19 | (imm & 0x7E0) << 20 | (imm & 0x1E) << 7 | (imm & 0x800) >> 4;
}

static inline uint32_t imm_j(uint32_t imm)
{
	// 20    -> 31
	// 10:1  -> 30:21
	// 11    -> 20
	// 19:12 -> 19:12
	return (imm & 0x100000) << 11 | (imm & 0x7FE) << 20 | (imm & 0x800) << 9 | (imm & 0xFF000);
}

struct ins_def;
typedef int (*ins_handler)(assembler *as, const struct ins_def *ins, parse_entry *ent);

static int pass1_default(assembler *as, const struct ins_def *ins, parse_entry *ent) { return 4; }

static int r_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent);
static int i_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent);
static int i_type_pass2_alt(assembler *as, const struct ins_def *ins, parse_entry *ent);
static int s_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent);
static int b_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent);
static int u_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent);
static int j_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent);
static int shift_imm_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent);

static ins_handler pass2_default[] = {
	r_type_pass2,
	i_type_pass2,
	s_type_pass2,
	b_type_pass2,
	u_type_pass2,
	j_type_pass2,
	NULL,
};

struct ins_def {
	const char mnemonic[8];
	enum rv32_type _type;
	uint8_t opcode;
	uint8_t funct3;
	uint8_t funct7;
	ins_handler pass1;
	ins_handler pass2;
};

static const struct ins_def ins_table[] = {
	{"lui", TYPE_U, 0x37},
	{"auipc", TYPE_U, 0x17},
	// jump
	{"jal", TYPE_J, 0x6F},
	{"jalr", TYPE_I, 0x67, 0, UNUSED, NULL, i_type_pass2_alt},
	// branch
	{"beq", TYPE_B, 0x63, 0},
	{"bne", TYPE_B, 0x63, 1},
	{"blt", TYPE_B, 0x63, 4},
	{"bge", TYPE_B, 0x63, 5},
	{"bltu", TYPE_B, 0x63, 6},
	{"bgeu", TYPE_B, 0x63, 7},
	// load
	{"lb", TYPE_I, 0x03, 0, UNUSED, NULL, i_type_pass2_alt},
	{"lh", TYPE_I, 0x03, 1, UNUSED, NULL, i_type_pass2_alt},
	{"lw", TYPE_I, 0x03, 2, UNUSED, NULL, i_type_pass2_alt},
	{"lbu", TYPE_I, 0x03, 4, UNUSED, NULL, i_type_pass2_alt},
	{"lhu", TYPE_I, 0x03, 5, UNUSED, NULL, i_type_pass2_alt},
	// store
	{"sb", TYPE_S, 0x23, 0, UNUSED, NULL, i_type_pass2_alt},
	{"sh", TYPE_S, 0x23, 1, UNUSED, NULL, i_type_pass2_alt},
	{"sw", TYPE_S, 0x23, 2, UNUSED, NULL, i_type_pass2_alt},
	// immediate arithmetic
	{"addi", TYPE_I, 0x13, 0},
	{"slti", TYPE_I, 0x13, 2},
	{"sltiu", TYPE_I, 0x13, 3},
	{"xori", TYPE_I, 0x13, 4},
	{"ori", TYPE_I, 0x13, 6},
	{"andi", TYPE_I, 0x13, 7},
	// shift immediate
	{"slli", TYPE_I, 0x13, 1, 0, NULL, shift_imm_pass2},
	{"srli", TYPE_I, 0x13, 5, 0, NULL, shift_imm_pass2},
	{"srai", TYPE_I, 0x13, 5, 0x20, NULL, shift_imm_pass2},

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

	// M extension
	{"mul", TYPE_R, 0x33, 0, 1},
	{"mulh", TYPE_R, 0x33, 1, 1},
	{"mulhsu", TYPE_R, 0x33, 2, 1},
	{"mulhu", TYPE_R, 0x33, 3, 1},
	{"div", TYPE_R, 0x33, 4, 1},
	{"divu", TYPE_R, 0x33, 5, 1},
	{"rem", TYPE_R, 0x33, 6, 1},
	{"remu", TYPE_R, 0x33, 7, 1},

	{"ecall", TYPE_I},
	{"ebreak", TYPE_I},
	{"fence", TYPE_I, 0x0F, 0},

	{"csrrw", TYPE_I, 0x73, 1},
	{"csrrs", TYPE_I, 0x73, 2},
	{"csrrc", TYPE_I, 0x73, 3},
	{"csrwi", TYPE_I, 0x73, 5},
	{"csrsi", TYPE_I, 0x73, 6},
	{"csrci", TYPE_I, 0x73, 7},
	{"mret", TYPE_R, 0x73, 0, 0x38},
	{"wfi", TYPE_R, 0x73, 0, 0x08},

	// pseudo instrunctions
	{"li", PSEUDO},
	{"la", PSEUDO},
	{"mv", PSEUDO},
	{"nop", PSEUDO},
	{"not", PSEUDO},
	{"neg", PSEUDO},
	{"j", PSEUDO},
	{"jr", PSEUDO},
	{"jal", PSEUDO},
	{"call", PSEUDO},
	{"ret", PSEUDO},
	{"beqz", PSEUDO},
	{"bnez", PSEUDO},
	{"bgt", PSEUDO},
	{"ble", PSEUDO},
	{"bgtu", PSEUDO},
	{"bleu", PSEUDO},

	{"csrr", PSEUDO},
	{"csrw", PSEUDO},
	{"csrri", PSEUDO},
	{"csrwi", PSEUDO},
};
#define N_INS (sizeof(ins_table) / sizeof(struct ins_def))

#define BUF_PUSH(D, B, S) \
	do { \
		size_t len = dlist_len(D); \
		dlist_resize(&(D), len + (S)); \
		memcpy(&(D)[len], &(B), (S)); \
	} while(0)

static int r_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent)
{
	uint32_t buf = 0;
	buf |= ins->opcode & OPCODE_MASK;
	if (ent->argc != 3)
		return -1;
	buf |= (ins->funct3 << FUNCT3_SHIFT) & FUNCT3_MASK;
	buf |= (ins->funct7 << FUNCT7_SHIFT) & FUNCT7_MASK;
	buf |= (map_reg(ent->argv[0]) << RD_SHIFT) & RD_MASK;
	buf |= (map_reg(ent->argv[1]) << RS1_SHIFT) & RS1_MASK;
	buf |= (map_reg(ent->argv[2]) << RS2_SHIFT) & RS2_MASK;
	BUF_PUSH(as->cur_section->buf, buf, sizeof(uint32_t));
	return 4;
}

// ins rd, rs1, imm
static int i_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent)
{
	uint32_t buf = 0, immd;
	if (ent->argc != 3)
		return ARG_MISMATCH;
	buf |= ins->opcode & OPCODE_MASK;
	buf |= (ins->funct3 << FUNCT3_SHIFT) & FUNCT3_MASK;
	buf |= (map_reg(ent->argv[0]) << RD_SHIFT) & RD_MASK;
	buf |= (map_reg(ent->argv[1]) << RS1_SHIFT) & RS1_MASK;
	immd = strtol(ent->argv[2], NULL, 0);
	buf |= imm_i(immd);
	BUF_PUSH(as->cur_section->buf, buf, sizeof(uint32_t));
	return 4;
}

// ins rd, imm(rs1)
static int i_type_pass2_alt(assembler *as, const struct ins_def *ins, parse_entry *ent)
{
	uint32_t buf = 0, immd;
	if (ent->argc != 2)
		return ARG_MISMATCH;
	buf |= ins->opcode & OPCODE_MASK;
	buf |= (ins->funct3 << FUNCT3_SHIFT) & FUNCT3_MASK;
	buf |= (map_reg(ent->argv[0]) << RD_SHIFT) & RD_MASK;
	char *arg_imm = strdup(ent->argv[1]);
	char *arg_rs1 = strchr(arg_imm, '(');
	if (!arg_rs1) {
		fprintf(stderr, "error: %s: argument parsing failed\n", ent->name);
		free(arg_imm);
		return -1;
	}
	*arg_rs1++ = '\0';
	arg_rs1 += strspn(arg_rs1, " \f\r\t\v");
	size_t rs1_len = strcspn(arg_rs1, " \f\r\t\v)");
	arg_rs1[rs1_len] = '\0';
	buf |= (map_reg(arg_rs1) << RS1_SHIFT) & RS1_MASK;
	immd = strtol(arg_imm, NULL, 0);
	buf |= imm_i(immd);
	BUF_PUSH(as->cur_section->buf, buf, sizeof(uint32_t));
	free(arg_imm);
	return 4;
}

static int s_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent)
{
	uint32_t buf = 0, immd;
	if (ent->argc != 3)
		return ARG_MISMATCH;
	buf |= ins->opcode & OPCODE_MASK;
	buf |= (ins->funct3 << FUNCT3_SHIFT) & FUNCT3_MASK;
	buf |= (map_reg(ent->argv[0]) << RS1_SHIFT) & RS1_MASK;
	buf |= (map_reg(ent->argv[1]) << RS2_SHIFT) & RS2_MASK;
	immd = strtol(ent->argv[2], NULL, 0);
	buf |= imm_s(immd);
	BUF_PUSH(as->cur_section->buf, buf, sizeof(uint32_t));
	return 4;
}

static int b_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent)
{
	uint32_t buf = 0, immd;
	if (ent->argc != 3)
		return ARG_MISMATCH;
	buf |= ins->opcode & OPCODE_MASK;
	buf |= (ins->funct3 << FUNCT3_SHIFT) & FUNCT3_MASK;
	buf |= (map_reg(ent->argv[0]) << RS1_SHIFT) & RS1_MASK;
	buf |= (map_reg(ent->argv[1]) << RS2_SHIFT) & RS2_MASK;
	immd = strtol(ent->argv[2], NULL, 0);
	buf |= imm_b(immd);
	BUF_PUSH(as->cur_section->buf, buf, sizeof(uint32_t));
	return 4;
}

static int u_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent)
{
	uint32_t buf = 0, immd;
	if (ent->argc != 2)
		return ARG_MISMATCH;
	buf |= ins->opcode & OPCODE_MASK;
	buf |= (map_reg(ent->argv[0]) << RD_SHIFT) & RD_MASK;
	immd = strtol(ent->argv[1], NULL, 0);
	buf |= immd << 12;
	BUF_PUSH(as->cur_section->buf, buf, sizeof(uint32_t));
	return 4;
}

static int j_type_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent)
{
	uint32_t buf = 0, immd;
	if (ent->argc != 2)
		return ARG_MISMATCH;
	buf |= ins->opcode & OPCODE_MASK;
	buf |= (map_reg(ent->argv[0]) << RD_SHIFT) & RD_MASK;
	immd = strtol(ent->argv[1], NULL, 0);
	buf |= imm_s(immd);
	BUF_PUSH(as->cur_section->buf, buf, sizeof(uint32_t));
	return 4;
}

static int shift_imm_pass2(assembler *as, const struct ins_def *ins, parse_entry *ent)
{
	uint32_t buf = 0;
	if (ent->argc != 3)
		return ARG_MISMATCH;
	buf |= ins->opcode & OPCODE_MASK;
	buf |= (ins->funct3 << FUNCT3_SHIFT) & FUNCT3_MASK;
	buf |= (ins->funct7 << FUNCT7_SHIFT) & FUNCT7_MASK;
	buf |= (map_reg(ent->argv[0]) << RD_SHIFT) & RD_MASK;
	buf |= (map_reg(ent->argv[1]) << RS1_SHIFT) & RS1_MASK;
	int shmat = strtol(ent->argv[2], NULL, 0);
	buf |= (shmat << RS2_SHIFT) & RS2_MASK;
	BUF_PUSH(as->cur_section->buf, buf, sizeof(uint32_t));
	return 4;
}

int ins_pass1(assembler *as, parse_entry *ent)
{
	ins_handler handler = NULL;
	int ret;
	for (int i = 0; i < N_INS; i++) {
		if (!strcmp(ent->name, ins_table[i].mnemonic)) {
			handler = ins_table[i].pass1;
			if (!handler)
				handler = pass1_default;
			if (handler) {
				ret = handler(as, &ins_table[i], ent);
				if (ret == SKIP_HANDLER)
					continue;
				return ret;
			}
		}
	}
	fprintf(stderr, "error: pass1: unknown instruction %s\n", ent->name);
	return -1;
}

int ins_pass2(assembler *as, parse_entry *ent)
{
	ins_handler handler = NULL;
	size_t ret;
	for (int i = 0; i < N_INS; i++) {
		if (!strcmp(ent->name, ins_table[i].mnemonic)) {
			handler = ins_table[i].pass2;
			if (!handler)
				handler = pass2_default[ins_table[i]._type];
			if (handler) {
				ret = handler(as, &ins_table[i], ent);
				if (ret == SKIP_HANDLER)
					continue;
				else if (ret == ARG_MISMATCH) {
					fprintf(stderr, "error: argument count mismatch for %s\n", ent->name);
				}
				return ret;
			}
		}
	}
	fprintf(stderr, "error: pass2: unknown instruction %s\n", ent->name);
	return -1;
}
