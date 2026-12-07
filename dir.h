#ifndef __DIR_H
#define __DIR_H
#include "asm.h"
#include "parser.h"

extern int dir_pass1(assembler *as, parse_entry *ent);
extern int dir_pass2(assembler *as, parse_entry *ent);
#endif // __DIR_H
