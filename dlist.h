#ifndef __DLIST_H
#define __DLIST_H

#include <stddef.h>

void *dlist_new(size_t n, size_t elm_size);
void dlist_del(void *p);
int _dlist_resize(void **p, size_t n);
void *_dlist_add1(void **p);
int _dlist_push_back_ref(void **p, void *item);
int _dlist_pop_ref(void **p, void *item);
size_t dlist_len(void *p);

#define dlist_add1(P) _dlist_add1((void **)(P))
#define dlist_resize(P, N) _dlist_resize((void **)(P), N)
#define dlist_push_back_ref(P, I) _dlist_push_back_ref((void **)(P), I)
#define dlist_push_back(D, E, T) \
	({ \
		T __t = (E); \
		_dlist_push_back_ref((void **)D, &__t); \
	 })
#define dlist_pop_ref(P, I) _dlist_pop_ref((void **)(P), I)
#define dlist_pop(P, T) \
	({ \
	 	T __t; \
		_dlist_pop_ref((void **)(P), &__t); \
		__t; \
	})
#endif // __DLIST_H
