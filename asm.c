#include <stdlib.h>
#include <string.h>
#include "asm.h"
#include "dlist.h"
#include "parser.h"
#include "ins.h"
#include "dir.h"

static int init_section(struct section *s, const char *name)
{
	if (!s)
		return -1;
	s->name = strdup(name);
	s->start = 0x00010000;
	s->loc = 0;
	s->buf = dlist_new(0, sizeof(uint8_t));

	return 0;
}

assembler *asm_new()
{
	assembler *as = NULL;
	as = calloc(1, sizeof(assembler));
	if (!as)
		goto exit_err;

	as->sections = dlist_new(3, sizeof(struct section));
	init_section(&as->sections[0], "text");
	init_section(&as->sections[1], "data");
	init_section(&as->sections[2], "bss");
	as->cur_section = &as->sections[0];

	as->symbols = dlist_new(0, sizeof(struct symbol));
	as->constants = dlist_new(0, sizeof(struct constant));

	return as;
exit_err:
	asm_del(as);
	return NULL;
}

extern void asm_del(assembler *as)
{
	if (!as)
		return;
	
	size_t n_sections = dlist_len(as->sections);
	for (int i = 0; i < n_sections; i++) {
		free(as->sections[i].name);
		dlist_del(as->sections[i].buf);
	}
	dlist_del(as->sections);

	size_t n_symbols = dlist_len(as->symbols);
	for (int i = 0; i < n_symbols; i++)
		free(as->symbols[i].name);
	dlist_del(as->symbols);

	size_t n_constants = dlist_len(as->constants);
	for (int i = 0; i < n_constants; i++)
		free(as->constants[i].name);
	dlist_del(as->constants);
	free(as);
}

int asm_assemble(assembler *as, parse_entry *parse_lst)
{
	size_t n_parse_lst = dlist_len(parse_lst);

	for (int i = 0; i < n_parse_lst; i++)
		asm_pass1(as, &parse_lst[i]);

	size_t n_sections = dlist_len(as->sections);
	for (int i = 1; i < n_sections; i++) {
		struct section *cur, *prev;
		cur = &as->sections[i];
		prev = &as->sections[i - 1];
		cur->start = prev->start + prev->loc;
		// 16-byte align
		cur->start -= 1;
		cur->start &= ~0xF;
		cur->start += 0x10;
	}

	for (int i = 0; i < n_sections; i++)
		as->sections[i].loc = 0;

	for (int i = 0; i < n_parse_lst; i++)
		asm_pass2(as, &parse_lst[i]);

	return 0;
}

int asm_pass1(assembler *as, parse_entry *input)
{
	int ret = 0;
	if (!input->name)
		return -1;
	if (input->_type == INSTRUCTION) {
		if ((ret = ins_pass1(as, input)) < 0)
			return -1;
	} else if (input->_type == LABEL) {
		struct symbol t = {
			.name = strdup(input->name),
			.section = as->cur_section,
			.loc = as->cur_section->loc,
			.global = false,
		};
		dlist_push_back_ref(&as->symbols, &t);
	} else if (input->_type == DIRECTIVE) {
		if ((ret = dir_pass1(as, input)) < 0)
			return -1;
	}
	as->cur_section->loc += ret;
	return 0;
}

int asm_pass2(assembler *as, parse_entry *input)
{
	int ret = 0;
	if (!input->name)
		return -1;
	if (input->_type == INSTRUCTION) {
		if ((ret = ins_pass2(as, input)) < 0)
			return -1;
	} else if  (input->_type == LABEL) {
		return 0;
	} else if (input->_type == DIRECTIVE) {
		if ((ret = dir_pass2(as, input)) < 0)
			return -1;
	}
	as->cur_section->loc += ret;
	return 0;
}

struct symbol *sym_lookup(assembler *as, const char *name)
{
	size_t n_symbols = dlist_len(as->symbols);
	for (int i = 0; i < n_symbols; i++) {
		if (!strcmp(as->symbols[i].name, name))
			return &as->symbols[i];
	}
	return NULL;
}

struct constant *const_lookup(assembler *as, const char *name)
{
	size_t n_constants = dlist_len(as->constants);
	for (int i = 0; i < n_constants; i++) {
		if (!strcmp(as->constants[i].name, name))
			return &as->constants[i];
	}
	return NULL;
}
