#include	"unibase.h"
/*
 *	Byte compare of size bytes
 */
cmp(a,b,size)
register var	*a, *b;
register size;
{
	while (size-- && *a++ == *b++)
		;
	return a[-1] - b[-1];
}
