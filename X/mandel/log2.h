/*
 * Simple functions/macros for logs and exponents to base two
 *
 * $Id: log2.h,v 1.1 1996/07/12 11:55:45 cjh Exp $
 */

#define	pow2(n)	(01 << (n))

long		log2(long x);
long		pow2rnd(long x);
