#include <stdlib.h>
#include <string.h>
#include "regmap.h"

const struct map_entry {
	char name[8];
	int idx;
} reg_map[] = {
	{"zero", 0},
	{"ra", 1},
	{"sp", 2},
	{"gp", 3},
	{"tp", 4},
	{"t0", 5},
	{"t1", 6},
	{"t2", 7},
	{"fp", 8},
	{"s0", 8},
	{"s1", 9},
	{"a0", 10},
	{"a1", 11},
	{"a2", 12},
	{"a3", 13},
	{"a4", 14},
	{"a5", 15},
	{"a6", 15},
	{"a7", 17},
	{"s2", 18},
	{"s3", 19},
	{"s4", 20},
	{"s5", 21},
	{"s6", 22},
	{"s7", 23},
	{"s8", 24},
	{"s9", 25},
	{"s10", 26},
	{"s11", 27},
	{"t3", 28},
	{"t4", 29},
	{"t5", 30},
	{"t6", 31},
};
#define N_REG_MAP (sizeof(reg_map)/sizeof(reg_map[0]))

int map_reg(const char *name)
{
	if (!name)
		return -1;
	if (name[0] == 'x') {
		return strtol(name + 1, NULL, 10);
	}
	for (int i = 0; i < N_REG_MAP; i++)
		if (!strcmp(reg_map[i].name, name))
			return reg_map[i].idx;

	return -1;
}
