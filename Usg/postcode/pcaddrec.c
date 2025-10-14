/* 
 *	Append a record to the postcode file.
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 */
#define	EXTERN	extern
#include	"pc.h"

long
pcaddrec(num, pc, data)
long    num;
int	pc;
char    *data;
{
	register int	x;
	long		r;
	static	long	a;	/* Location of previous entry */

	pclink(r = a, num, pc);	/* Link previous entry to this one */
	x = strlen(data);
	data[x-1] |= 0x80;	/* Set 8th bit to indicate end of string */
	write(fd, data, x);
	a += sizeof(long)+x;
	return r;
}
