#ifndef __PARSER_H
#define __PARSER_H

#include <stdio.h>
#include <ctype.h>

enum entry_type {
	DIRECTIVE,
	LABEL,
	INSTRUCTION,
};

typedef struct parse_entry {
	enum entry_type _type;
	char *name;
	char *arg;
} parse_entry;

extern parse_entry *parse(FILE *stream);

void free_parse_entry(parse_entry *ent);
#endif // __PARSER_H
