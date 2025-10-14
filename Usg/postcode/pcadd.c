/* 
 *	Insert a link in the postcode index file.
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 */
#define	EXTERN	extern
#include	"pc.h"

pcadd(pc, value)
int	pc;
long    value;
{
	char    g;
	long    l;
	long    *lp;
	long    map[100];

	lseek(fi, (long) (pc / 100), 0);
	if (read(fi, &g, 1) != 1 || g == 0)
	{
		l = lseek(fi, 0L, 2);
		if (l < 100)
			l = 100;
		g = (l-100) / (sizeof(long) * 100)+1;
		lseek(fi, (long) (pc / 100), 0);
		write(fi, &g, 1);
		for (lp = map; lp < map+100; *lp++ = -1L);
	}
	else
	{
		l = 100+(g-1) * sizeof(long) * 100;
		lseek(fi, l, 0);
		if (read(fi, map, sizeof(long) * 100) != sizeof(long) * 100)
		{
			printf("Tab2 not found!\n");
			for (lp = map; lp < map+100; *lp++ = -1L);
		}
	}
	map[pc % 100] = value;
	lseek(fi, l, 0);
	write(fi, map, sizeof(long) * 100);
}
