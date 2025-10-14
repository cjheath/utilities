/* 
 *	Given a postcode, look up the first place having it.
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 */
#define	EXTERN	extern
#include	"pc.h"

long
pclist(pc)
int	pc;
{
	char    g;
	long    l;

	/*
	 *	Index using first base 100 digit.
	 */
	lseek(fi, (long) pc / 100, 0);
	if (read(fi, &g, 1) != 1 || g == 0)
		return -1;

	/*
	 *	Index using second base 100 digit.
	 */
	l = 100+(g-1) * sizeof(long) * 100;
	l += sizeof(long) * (pc % 100);
	lseek(fi, l, 0);
	if (read(fi, &l, sizeof(long)) != sizeof(long))
		return -1;	/* Oops, no such postcode */

	return l;		/* Got it. */
}
