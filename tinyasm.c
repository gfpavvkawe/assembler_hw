#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "asm.h"
#include "dlist.h"
#include "parser.h"

int main(int argc, char *argv[])
{
	FILE *src = NULL;
	FILE *dst = NULL;

	assembler *as = asm_new();

	parse_entry *parse_lst = parse(stdin);
	/*
	parse_entry *parse_lst = dlist_new(0, sizeof(parse_entry));
	for (;;) {
		parse_entry *ent = dlist_add1(&parse_lst);
		if (parse_ent(stdin, ent) < 0) {
			dlist_pop_ref(&parse_lst, NULL);
			break;
		}
		switch(ent->_type) {
			case DIRECTIVE:
				puts("type: directive");
				break;
			case LABEL:
				puts("type: label");
				break;
			case INSTRUCTION:
				puts("type: instruction");
				break;
		}
		if (ent->name)
			printf("name: %s\n", ent->name);
		if (!strcmp(ent->name, "quit"))
			break;
		for (int i = 0; i < ent->argc; i++)
			printf("argv[%d] = \"%s\"\n", i, ent->argv[i]);
	}
	*/
	asm_assemble(as, parse_lst);

	size_t n_parse_lst = dlist_len(parse_lst);
	size_t n_sections = dlist_len(as->sections);

	puts("sections:");
	for (int i = 0; i < n_sections; i++)
		printf(".%s\tstart: %u, loc: %u\n", as->sections[i].name, as->sections[i].start, as->sections[i].loc);

	puts("constants:");
	size_t n_constants = dlist_len(as->constants);
	for (int i = 0; i < n_constants; i++) {
		printf("%s: %d\n", as->constants[i].name, as->constants[i].value);
	}

	puts("symbols:");
	size_t n_symbols = dlist_len(as->symbols);
	for (int i = 0; i < n_symbols; i++) {
		printf("sym: %s, sect: %s, loc: %u, global: %s\n",
			as->symbols[i].name,
			as->symbols[i].section->name,
		 	as->symbols[i].loc,
		 	as->symbols[i].global ? "true" : "false"
		 );
	}

	for (int i = 0; i < n_parse_lst; i++) {
		free_parse_entry(&parse_lst[i]);
	}
	dlist_del(parse_lst);

	dst = fopen("prog.bin", "w");
	fwrite(as->sections[0].buf, dlist_len(as->sections[0].buf), 1, dst);
	fseek(dst, as->sections[1].start - as->sections[0].start, SEEK_SET);
	fwrite(as->sections[1].buf, dlist_len(as->sections[1].buf), 1, dst);
	fclose(dst);
	asm_del(as);

	return 0;

	if (argc < 3) {
		fprintf(stderr, "usage: %s source_file out_path\n", argv[0]);
		return EXIT_FAILURE;
	}

	if ((src = fopen(argv[1], "r")) == NULL) {
	 	perror("error opening source file");
		return EXIT_FAILURE;
	}

	if ((dst = fopen(argv[2], "w")) == NULL) {
		perror("error opening dest file");
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
