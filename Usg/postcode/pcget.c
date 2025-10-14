/* 
 *	Read a postcode file entry.
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 */
#define	EXTERN	extern
#include	"pc.h"

long
pcget(from, data)
long    from;
char    *data;
{
	register        i;
	long    l;

	l = pcnext(from);	/* Leaves file in correct posn */
	*data = '\0';
	while (read(fd, data, 1) == 1 && (*data & 0x80) == 0)
		data++;
	*data++ &= 0x7F;
	*data = '\0';
	return l;
}
