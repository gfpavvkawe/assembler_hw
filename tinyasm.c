#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dlist.h"
#include "parser.h"

int main(int argc, char *argv[])
{
	FILE *src = NULL;
	FILE *dst = NULL;

	parse_entry *parse_table = dlist_new(0, sizeof(parse_entry));
	for (;;) {
		parse_entry *ent = dlist_add1(&parse_table);
		if (parse(stdin, ent) < 0)
			break;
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
	size_t n_parse_table = dlist_len(parse_table);
	for (int i = 0; i < n_parse_table; i++) {
		free_parse_entry(&parse_table[i]);
	}
	dlist_del(parse_table);
	return 0;

	if (argc < 3) {
		fprintf(stderr, "usage: %s source_file out_path\n", argv[0]);
		return EXIT_FAILURE;
	}

	if ((src = fopen(argv[1], "r")) == NULL) {
	 	perror("error opening source file");
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
