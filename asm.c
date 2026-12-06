#include <stdlib.h>
#include <string.h>
#include "asm.h"
#include "dlist.h"

static int init_section(struct section *s, const char *name)
{
	if (!s)
		return -1;
	s->name = strdup(name);
	s->start = s->loc = 0;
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
	init_section(&as->sections[0], ".text");
	init_section(&as->sections[1], ".data");
	init_section(&as->sections[2], ".bss");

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
