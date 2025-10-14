#include	"unibase.h"
/*
 *	Copy size bytes from to
 *	taking care of overlapping memory areas.
 */
copy(to,from,size)
register var	*to, *from;
register size;
{
	if (to > from) {
		to += size;
		from += size;
		while (size--)
			*--to = *--from;
	} else while (size--)
		*to++ = *from++;
}
