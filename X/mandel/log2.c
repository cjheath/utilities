/*
 * Simple functions/macros for logs and exponents to base two
 *
 * $Id: log2.c,v 1.1 1996/07/12 11:55:45 cjh Exp $
 */
#include	<log2.h>

/*
 *	Get the log to base 2 of the nearest power of 2 greater than x.
 */
long
log2(long x)
{
	register int	lg2;
	long		pw2;

	if (x <= 0)
		return 1;
	for (lg2 = 0, pw2 = 01; pw2 < x; pw2 <<= 1, lg2++)
		;
	return lg2;
}

/*
 *	Round up x to nearest power of two
 */
long
pow2rnd(long x)
{
	long	pw2;

	if (x <= 0)
		return 1;
	for (pw2 = 01; pw2 < x; pw2 <<= 1)
		;
	return pw2;
}
