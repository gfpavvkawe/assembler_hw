#ifndef __ASM_H
#define __ASM_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "parser.h"

struct section {
	char *name;
	uint32_t start;
	uint32_t loc;
	uint8_t *buf;
};

struct symbol {
	char *name;
	struct section *section;
	uint32_t loc;
	bool global;
};

struct constant {
	char *name;
	uint32_t value;
};

typedef struct assembler {
	struct section *sections;
	struct section *cur_section;
	struct symbol *symbols;
	struct constant *constants;
} assembler;

extern assembler *asm_new();
extern void asm_del(assembler *as);
extern int asm_pass1(assembler *as, parse_entry *input);
extern int asm_pass2(assembler *as, parse_entry *input);

#endif // __ASM_H
