/* 
 *	Read the link that preceeds a postcode file entry.
 *	Opposite of pclink().
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 */
#define	EXTERN	extern
#include	"pc.h"

long
pcnext(add)
long    add;
{
	register        i;
	long    l;

	lseek(fd, add, 0);
	if (read(fd, &l, sizeof(long)) != sizeof(long))
		return -1L;
	return l;
}
