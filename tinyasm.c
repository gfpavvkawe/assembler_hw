#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

int main(int argc, char *argv[])
{
	FILE *src = NULL;
	FILE *dst = NULL;

	for (int i = 0; i < 3; i++) {
		parse_entry *ent = parse(stdin);
		if (!ent)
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
		if (ent->arg)
			printf("arg: %s\n", ent->arg);
		if (!strcmp(ent->name, ".quit"))
			break;
		free_parse_entry(ent);
	}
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
