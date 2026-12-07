#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "dlist.h"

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

parse_entry *parse(FILE *stream)
{
	parse_entry *parse_lst = dlist_new(0, sizeof(parse_entry));
	if (!parse_lst)
		return NULL;

	for (;;) {
		parse_entry *ent = dlist_add1(&parse_lst);
		if (parse_ent(stream, ent) < 0) {
			dlist_pop_ref(&parse_lst, NULL);
			break;
		}
	}

	return parse_lst;
}

int parse_ent(FILE *stream, parse_entry *ent)
{
	//static parse_entry ent;

	size_t argbuflen = 0;

	char buf[BUFSIZE];
	int c = ' ', i = 0;
	memset(ent, 0, sizeof(parse_entry));

	consume(stream, isspace(c));

	// 주석
	if (c == '#') {
		consume(stream, c != '\n');
		return parse_ent(stream, ent);
	}

	if (c == '.') {
		ent->_type = DIRECTIVE;
		c = efgetc(stream);
	}

	cond_read(stream, c == ':' || isspace(c));
	ent->name = strdup(buf);
	if(c == ':') {
		ent->_type = LABEL;
		return 0;
	}

	consume(stream, isspace(c) && c != '\n');

	cond_read(stream, c == '\n');
	ent->argc = parse_args(buf, &ent->argv);
	return 0;
exit_err:
	free_parse_entry(ent);
	return -1;
}

void free_parse_entry(parse_entry *ent)
{
	if (ent) {
		free(ent->name);
		free(ent->argv);
	}
}

int parse_args(char *s, char ***argv)
{
	char buf[BUFSIZE];
	int indices[128];
	int argc = 0;
	int pos = 0, len, end;

	if (!s)
		return 0;

	for (int i = 0; i < 128; i++) {
		s += strspn(s, " \f\r\t\v");
		if (*s == '"') {
			buf[pos] = '"';
			end = parse_string(s, buf + pos + 1);
			len = strlen(buf + pos);
		} else {
			end = len = strcspn(s, ",\n");
			while (len > 0 && isspace(s[len - 1]))
				len--;
			memcpy(buf + pos, s, len);
			buf[pos + len] = '\0';
		}
		indices[argc++] = pos;
		pos += len + 1;
		if (s[end] == '\n' || s[end] == '\0')
			break;
		s += end + 1;
	}

	*argv = malloc(sizeof(char *) * (argc + 1) + pos);
	char *p = (char *)*argv + sizeof(char *) * (argc + 1);
	memcpy(p, buf, pos);
	for (int i = 0; i < argc; i++)
		(*argv)[i] = p + indices[i];
	(*argv)[argc] = NULL;

	return argc;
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

size_t parse_string(char *src, char *dst)
{
	enum state {
		START,
		STRING,
		ESCAPE,
		ESCAPE_HEX,
		END
	};
	int c, i = 0;
	int hex_length = 0;
	int hex_value = 0;
	int write = 0;
	size_t n_read = 0;

	enum state state = START;

	while (state != END) {
		c = *src++;
		n_read++;
		if (c == '\0' || c == '\n') {
			fputs("string parsing error: unterminated string.\n", stderr);
			goto exit_err;
		}
		switch (state) {
			case START:
				if (c == '"')
					state = STRING;
				else if (!isspace(c)) {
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
			dst[i++] = write;
	}
	dst[i] = '\0';
	return n_read;

exit_err:
	return -1;
}
