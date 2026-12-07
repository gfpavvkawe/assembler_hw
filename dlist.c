#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dlist.h"

// https://graphics.stanford.edu/%7Eseander/bithacks.html#RoundUpPowerOf2
static inline size_t roundup_pow2(size_t n)
{
	if (n <= 0)
		return 1;
	n--;
	n |= n >> 1;
	n |= n >> 2;
	n |= n >> 4;
	n |= n >> 8;
	n |= n >> 16;
	n |= n >> 32;
	return n + 1;
}

struct dlist_hdr {
	size_t used;
	size_t size;
	size_t elm_size;
};

void *dlist_new(size_t n, size_t elm_size)
{
	struct dlist_hdr *p = NULL;
	size_t bufsize = roundup_pow2(n);
	p = malloc(sizeof(struct dlist_hdr) + elm_size * bufsize);
	if (!p)
		return NULL;
	p->used = n;
	p->size = roundup_pow2(n);
	p->elm_size = elm_size;

	return p + 1;
}

void dlist_del(void *p)
{
	if (!p)
		return;
	free((struct dlist_hdr *)p - 1);
}

int _dlist_resize(void **p, size_t n)
{
	struct dlist_hdr *hdr;
	if (!p || !*p)
		return -1;
	hdr = (struct dlist_hdr *)*p - 1;

	size_t newsize = roundup_pow2(n);
	if (hdr->size != newsize) {
		hdr = realloc(hdr, sizeof(struct dlist_hdr) + hdr->elm_size * newsize);
		if (!hdr)
			return -1;
		hdr->size = newsize;
		*p = hdr + 1;
	}
	hdr->used = n;
	return 0;
}

void *_dlist_add1(void **p)
{
	struct dlist_hdr *hdr;
	if (!p || !*p)
		return NULL;
	hdr = (struct dlist_hdr *)*p - 1;

	if (hdr->used >= hdr->size) {
		size_t newsize = hdr->size * 2;
		hdr = realloc(hdr, sizeof(struct dlist_hdr) + hdr->elm_size * newsize);
		if (!hdr)
			return NULL;
		hdr->size = newsize;
		*p = hdr + 1;
	}

	return (char *)(hdr + 1) + hdr->elm_size * hdr->used++;
}

int _dlist_push_back_ref(void **p, void *item)
{
	struct dlist_hdr *hdr;
	void *t = _dlist_add1(p);
	if (!t)
		return -1;
	hdr = (struct dlist_hdr *)*p - 1;
	memcpy(t, item, hdr->elm_size);
	
	return 0;
}

int _dlist_pop_ref(void **p, void *item)
{
	struct dlist_hdr *hdr;
	if (!p || !*p)
		return -1;
	hdr = (struct dlist_hdr *)*p - 1;

	if (hdr->used == 0)
		return -1;

	if (item) {
		void *t = (char *)(*p) + hdr->elm_size * (hdr->used - 1);
		memcpy(item, t, hdr->elm_size);
	}

	return _dlist_resize(p, hdr->used - 1);
}

size_t dlist_len(void *p)
{
	struct dlist_hdr *hdr = (struct dlist_hdr *)p - 1;
	return hdr->used;
}
