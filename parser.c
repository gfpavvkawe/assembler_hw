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

static char *parse_string(FILE *stream);
parse_entry *parse(FILE *stream)
{
	static parse_entry ent;

	char buf[BUFSIZE];
	int c = ' ', i = 0;
	ent = (parse_entry){._type = 0, .name = NULL, .arg = NULL};

	consume(stream, isspace(c));

	// 주석
	if (c == '#') {
		consume(stream, c != '\n');
		return parse(stream);
	}

	// ent = calloc(1, sizeof(parse_entry));

	// 지시어
	if (c == '.') {
		ent._type = DIRECTIVE;
		cond_read(stream, isspace(c));
		ent.name = strdup(buf);
		consume(stream, isspace(c) && c != '\n');
		if (!strcmp(ent.name, ".ascii") || !strcmp(ent.name, ".asciz")) {
			ungetc(c, stream);
			ent.arg = parse_string(stream);
			consume(stream, c != '\n');
		} else {
			cond_read(stream, c == '\n' || c == '#');
			ent.arg = strdup(buf);
		}
		if (c == '#')
			consume(stream, c != '\n');
		return &ent;
	}

	cond_read(stream, c == ':' || isspace(c));
	ent.name = strdup(buf);

	// 레이블
	if (c == ':') {
		ent._type = LABEL;
		ent.arg = NULL;
		return &ent;
	}

	//명령어
	ent._type = INSTRUCTION;
	cond_read(stream, c == '\n' || c == '#');
	ent.arg = strdup(buf);
	if (c == '#')
		consume(stream, c != '\n');
	return &ent;

exit_err:
	free_parse_entry(&ent);
	return NULL;
}

void free_parse_entry(parse_entry *ent)
{
	if (ent) {
		if (ent->name) free(ent->name);
		if (ent->arg) free(ent->arg);
		//free(ent);
	}
}

static int map_escape(int c) {
	static const char escape_map[][2] = {
		{'a', '\a'}, {'b', '\b'}, {'e', '\e'}, {'f', '\f'},
		{'n', '\n'}, {'r', '\r'}, {'t', '\t'}, {'v', '\v'},
	};
	#define N_ESCAPE (sizeof(escape_map)/sizeof(escape_map[0]))
	for (int i = 0; i < 8; i++)
		if (escape_map[i][0] == c)
			return escape_map[i][1];
	return c;
}

static char *parse_string(FILE *stream)
{
	enum state {
		START,
		STRING,
		ESCAPE,
		ESCAPE_HEX,
		END
	};
	int c, i = 0;
	char buf[BUFSIZE];
	int hex_length = 0;
	int hex_value = 0;
	int write = 0;

	enum state state = START;

	while (state != END) {
		c = efgetc(stream);
		printf("parse_string: c: %c state: %d, i: %d\n", c, state, i);
		switch (state) {
			case START:
				if (c == '"')
					state = STRING;
				else if (c == '\n') {
					state = END;
					break;
				} else if (!isspace(c)) {
					fprintf(stderr, "string parsing error\n");
					goto exit_err;
				}
				continue;
			case STRING:
				if (c == '\\')
					state = ESCAPE;
				else if (c == '"')
					state = END;
				else {
					write = c;
					break;
				}
				continue;
			case ESCAPE:
				if (c == 'x') {
					hex_length = 2;
					hex_value = 0;
					state = ESCAPE_HEX;
				} else {
					state = STRING;
					write = map_escape(c);
					break;
				}
				continue;
			case ESCAPE_HEX:
				if ('0' <= c && c <= '9')
					c -= '0';
				else if ('A' <= c && c <= 'F')
					c = c - 'A' + 10;
				else if ('a' <= c && c <= 'f')
					c = c - 'a' + 10;
				else
					goto exit_err;
				hex_value <<= 4;
				hex_value |= c;
				hex_length -= 1;
				if (hex_length == 0) {
					state = STRING;
					write = hex_value;
					break;
				}
				continue;
			case END:
				continue;
		}
		if (i < BUFSIZE - 1)
			buf[i++] = write;
	}
	buf[i] = '\0';
	printf("parse_string: buf: %s\n", buf);
	return strdup(buf);

exit_err:
	return NULL;
}
