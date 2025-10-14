/*
 * Linux malloc log module - calls real libc malloc
 */
#include	<stdlib.h>
#include	<unistd.h>
#include	<memory.h>

extern	void	_logmalloc(size_t sz);
extern	void	_logfree(size_t sz);

extern	__ptr_t	__libc_malloc(size_t sz);
extern	void	__libc_free(__ptr_t p);
extern	__ptr_t	__libc_realloc(__ptr_t p, size_t sz);

extern	__ptr_t	malloc(size_t sz);
extern	void	free(__ptr_t p);
extern	__ptr_t	realloc(__ptr_t p, size_t sz);
extern	__ptr_t	calloc(size_t __nmemb, size_t __size);

__ptr_t
malloc(size_t sz)
{
	void	*p;

	_logmalloc(sz);

	p = __libc_malloc(sz + 8);

	if (p)
		*(size_t*)p = sz;

	return (__ptr_t)((char*)p + 8);
}

void
free(__ptr_t p)
{
	(char*)p -= 8;

	_logfree(*(size_t*)p);
	__libc_free(p);
}

__ptr_t
realloc(__ptr_t p, size_t sz)
{
	void *np;

	(char*)p -= 8;

	_logfree(*(size_t*) p);
	_logmalloc(sz);

	np = __libc_realloc(p, sz + 8);

	if (np)
		*(size_t*)np = sz;

	return (__ptr_t)((char*)np + 8);
}

__ptr_t 
calloc(size_t nmemb, size_t msz)
{
	void	*p;
	size_t	tot_sz;

	tot_sz = nmemb * msz;

	_logmalloc(tot_sz);

	p = __libc_malloc(tot_sz + 8);

	if (p)
	{
		memset(p+8, '\0', tot_sz);
		*(size_t*)p = tot_sz;
	}

	return (__ptr_t)((char*)p + 8);
}
