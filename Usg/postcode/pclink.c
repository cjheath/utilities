/* 
 *	Write out the link that preceeds a postcode file entry
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 */
#define	EXTERN	extern
#include	"pc.h"

pclink(add, to, pc)
int	pc;
long    add, to;
{
	register int	i;
	long		l;

	l = (to & 0x7FFFF)+((long) pc << 19);
	lseek(fd, add, 0);
	write(fd, &l, sizeof(long));
}
