#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "dlist.h"
#include "dir.h"
#include "asm.h"
#include "parser.h"

typedef int (*dir_handler)(assembler *as, parse_entry *ent, uintptr_t extra);

static int section_handler(assembler *as, parse_entry *ent, uintptr_t extra)
{
	as->cur_section = &as->sections[extra];
	return 0;
}

static int global_handler(assembler *as, parse_entry *ent, uintptr_t extra)
{
	struct symbol *sym  = NULL;
	if (ent->argc != 1)
		return -1;
	size_t n_symbols = dlist_len(as->symbols);
	for (int i = 0; i < n_symbols; i++) {
		sym = &as->symbols[i];
		if (!strcmp(sym->name, ent->argv[0])) {
			sym->global = true;
			return 0;
		}
	}

	return -1;
}

static int equ_handler(assembler *as, parse_entry *ent, uintptr_t extra)
{
	struct constant *con = NULL;
	int32_t value = 0;
	size_t n_constants = dlist_len(as->constants);
	if (ent->argc != 2)
		return -1;
	value = strtol(ent->argv[1], NULL, 0);
	for (int i = 0; i < n_constants; i++) {
		con = &as->constants[i];
		if (!strcmp(con->name, ent->argv[0])) {
			fprintf(stderr, "error: constant %s already exists.\n", con->name);
			return -1;
		}
	}
	con = dlist_add1(&as->constants);
	con->name = strdup(ent->argv[0]);
	con->value = value;
	return 0;
}

static int data_pass1(assembler *as, parse_entry *ent, uintptr_t extra) { return ent->argc * extra; }
static int data_pass2(assembler *as, parse_entry *ent, uintptr_t extra)
{
	union {
		uint8_t *u8;
		uint16_t *u16;
		uint32_t *u32;
	} buf;
	size_t bufsz = data_pass1(as, ent, extra);
	if (ent->argc <= 0)
		return 0;
	buf.u8 = malloc(bufsz);

	for (int i = 0; i < ent->argc; i++) {
		const char *arg = ent->argv[i];
		uint32_t v = 0;
		if (arg[0] == '_' || isalpha(arg[0])) {
			struct constant *con = const_lookup(as, arg);
			struct symbol *sym = sym_lookup(as, arg);
			if (con)
				v = con->value;
			else if (sym)
				v = sym->section->start + sym->loc;
			else {
				fprintf(stderr, "error: constant or symbol %s not found\n", arg);
				free(buf.u8);
				return -1;
			}
		} else
			v = strtol(ent->argv[i], NULL, 0);
		if (extra == 1)
			buf.u8[i] = v;
		else if (extra == 2)
			buf.u16[i] = v;
		else if (extra == 4)
			buf.u32[i] = v;
	}

	size_t len_cur = as->cur_section->loc;
	dlist_resize(&as->cur_section->buf, len_cur + bufsz);
	memcpy(&as->cur_section->buf[len_cur], buf.u8, bufsz);

	free(buf.u8);
	return bufsz;
}

static int str_pass1(assembler *as, parse_entry *ent, uintptr_t extra)
{
	size_t sum = 0;
	for (int i = 0; i < ent->argc ; i++)
		sum += strlen(ent->argv[i] + 1) + extra;
	return sum;
}

static int str_pass2(assembler *as, parse_entry *ent, uintptr_t extra)
{
	size_t len = 0;
	size_t buflen = as->cur_section->loc;
	size_t newlen = buflen + str_pass1(as, ent, extra);
	size_t pos = buflen;
	dlist_resize(&as->cur_section->buf, newlen);
	for (int i = 0; i < ent->argc ; i++) {
		len = strlen(ent->argv[i] + 1) + extra;
		memcpy(as->cur_section->buf + pos, ent->argv[i] + 1, len);
		pos += len;
	}
	return pos - buflen;
}

static int space_handler(assembler *as, parse_entry *ent, uintptr_t extra)
{
	if (ent->argc != 1)
		return -1;
	int val =  strtol(ent->argv[0], NULL, 0);

	if (val < 1) {
		fprintf(stderr, "error: space should be positive.\n");
		return -1;
	}

	dlist_resize(&as->cur_section->buf, as->cur_section->loc + val);
	memset(as->cur_section->buf + as->cur_section->loc, 0, val);

	return val;
}

static int align_handler(assembler *as, parse_entry *ent, uintptr_t extra)
{
	if (ent->argc != 1)
		return -1;
	int val =  strtol(ent->argv[0], NULL, 0);

	if (val < 1) {
		fprintf(stderr, "error: align should be positive.\n");
		return -1;
	}

	uint32_t target = as->cur_section->loc;
	target -= 1;
	target &= ~((1 << val) - 1);
	target += (1 << val);
	dlist_resize(&as->cur_section->buf, target);
	uint32_t diff = target - as->cur_section->loc;
	memset(as->cur_section->buf + as->cur_section->loc, 0, diff);
	printf("align: %u -> %u\n", as->cur_section->loc, target);
	return target - as->cur_section->loc;
}

static const struct dir_def {
	char name[16];
	dir_handler pass1;
	dir_handler pass2;
	uintptr_t extra_arg;
} dir_tab[] = {
	{"text", section_handler, section_handler, 0},
	{"data", section_handler, section_handler, 1},
	{"bss", section_handler, section_handler, 2},
	{"global", NULL, global_handler},
	{"globl", NULL, global_handler},
	{"equ", equ_handler, NULL},
	{"byte", data_pass1, data_pass2, 1},
	{"half", data_pass1, data_pass2, 2},
	{"word", data_pass1, data_pass2, 4},
	{"ascii", str_pass1, str_pass2, 0},
	{"asciz", str_pass1, str_pass2, 1},
	{"space", space_handler, space_handler},
	{"align", align_handler, align_handler},
};
#define N_DIR_DEF (sizeof(dir_tab) / sizeof(dir_tab[0]))

int dir_pass1(assembler *as, parse_entry *ent)
{
	dir_handler handler;
	for (int i = 0; i < N_DIR_DEF; i++)
		if (!strcmp(dir_tab[i].name, ent->name)) {
			handler = dir_tab[i].pass1;
			if (handler)
				return handler(as, ent, dir_tab[i].extra_arg);
			else
				return 0;
		}
	return -1;
}

int dir_pass2(assembler *as, parse_entry *ent)
{
	dir_handler handler;
	for (int i = 0; i < N_DIR_DEF; i++)
		if (!strcmp(dir_tab[i].name, ent->name)) {
			handler = dir_tab[i].pass2;
			if (handler)
				return handler(as, ent, dir_tab[i].extra_arg);
			else
				return 0;
		}
	return -1;
}
