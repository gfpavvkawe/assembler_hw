#include <stdlib.h>
#include <string.h>
#include "parser.h"

#define BUFSIZE 4096

#define efgetc(S) ({ int c = fgetc(S); if (c == EOF) goto exit_err; c; })
#define consume(S, C) while (C) {c = efgetc(S); }
#define cond_read(S, C) \
	do { \
		for (i = 0; i < BUFSIZE - 1; i++) { \
			if (C) \
				break; \
			buf[i] = c; \
			c = efgetc(S); \
		} \
		buf[i] = '\0' ; \
		consume((S), !(C)); /* 나머지는 무시 */ \
	} while(0)

static parse_entry *parse_directive_arg(FILE *stream, parse_entry *ent);
parse_entry *parse(FILE *stream)
{
//#define consume(S, C) while (c = efgetc(S), (C));

	char buf[BUFSIZE];
	int c = ' ', i = 0;
	parse_entry *ent = NULL;

	consume(stream, isspace(c));

	// 주석
	if (c == '#') {
		consume(stream, c != '\n');
		return parse(stream);
	}

	ent = calloc(1, sizeof(parse_entry));

	// 지시어
	if (c == '.') {
		ent->_type = DIRECTIVE;
		cond_read(stream, isspace(c));
		ent->name = strdup(buf);
		consume(stream, isspace(c));
		cond_read(stream, c == '\n' || c == '#');
		ent->arg = strdup(buf);
		if (c == '#')
			consume(stream, c != '\n');
		return ent;
	}

	cond_read(stream, c == ':' || isspace(c));
	ent->name = strdup(buf);

	// 레이블
	if (c == ':') {
		ent->_type = LABEL;
		ent->arg = NULL;
		return ent;
	}

	//명령어
	ent->_type = INSTRUCTION;
	cond_read(stream, c == '\n' || c == '#');
	ent->arg = strdup(buf);
	if (c == '#')
		consume(stream, c != '\n');
	return ent;

exit_err:
	free_parse_entry(ent);
	return NULL;
}

void free_parse_entry(parse_entry *ent)
{
	if (ent) {
		if (ent->name) free(ent->name);
		if (ent->arg) free(ent->arg);
		free(ent);
	}
}

static char *parse_string(FILE *stream)
{
	return NULL;
}

static parse_entry *parse_directive_arg(FILE *stream, parse_entry *ent)
{
	if (!strcmp(ent->name, "string")) {

	}

	return ent;
}
