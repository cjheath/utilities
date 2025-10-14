/*
 *	Variable data types.
 */

#ifndef	ALIGN
#define	vitem(i,p,t)	(*(i) = *(t *)(p))	/* No alignment needed */
#define	vnext(p,t)	((p)+=sizeof(t))
#else
	/* this macro copies a type t from p into i */
#define	vitem(i,p,t)	(movmem((i),(p),sizeof(t))
#define	vnext(p,t)	(p = ((p+2*ALIGNSIZ-1)&~(ALIGNSIZ-1)))
#endif

#define	voitem(i,p,t,o)	vitem(i,p+o,t)
#define	voffs(p1,p2)	((var *)(p1) - (var *)(p2))
