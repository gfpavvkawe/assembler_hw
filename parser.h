#ifndef __PARSER_H
#define __PARSER_H

#include <stdio.h>
#include <ctype.h>

enum entry_type {
	INSTRUCTION = 0, 
	DIRECTIVE,
	LABEL,
};

typedef struct parse_entry {
	enum entry_type _type;
	char *name;
	int argc;
	char **argv;
} parse_entry;

extern size_t parse_string(char *src, char *dst);
extern int parse_args(char *s, char ***argv);
extern parse_entry *parse(FILE *stream);
extern int parse_ent(FILE *stream, parse_entry *ent);

void free_parse_entry(parse_entry *ent);
#endif // __PARSER_H
