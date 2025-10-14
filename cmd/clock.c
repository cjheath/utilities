/*
 *	Clock program
 *
 *	Author: Clifford Heath, Hewlett Packard Australian Software Operation.
 *		(uucp, mail: [hpfcla!]hpausla!cjh, ACSnet: cjh@hpausla.oz)
 *
 */

char	*face[] =
{
	"  ___________________",
	" /                   \\",
	"/    11    12    1    \\",
	"|                     |",
	"| 10                2 |",
	"|                     |",
	"| 9        .        3 |",
	"|                     |",
	"| 8                 4 |",
	"|                     |",
       "\\    7     6     5    /",
       " \\___________________/",
	(char *)0
};

#define	CENTREX	12
#define	CENTREY	7

struct	hand
{
	char	c;
	int	div, line, col;
}
	bhand[20] =		/* Big hand */
{
	{ '^', 0, 3, 11 },
	{ '^', 2, 3, 13 },
	{ '7', 5, 3, 15 },
	{ '7', 8, 4, 17 },
	{ '>', 12, 5, 18 },

	{ '>', 15, 6, 18 },
	{ '>', 18, 7, 18 },
	{ '\\', 23, 8, 17 },
	{ '\\', 26, 9, 15 },
	{ 'v', 28, 9, 13 },

	{ 'v', 30, 9, 11 },
	{ 'v', 32, 9, 9 },
	{ 'L', 35, 9, 7 },
	{ 'L', 38, 8, 5 },
	{ '<', 42, 7, 4 },

	{ '<', 45, 6, 4 },
	{ '<', 48, 5, 4 },
	{ '\\', 52, 4, 5 },
	{ '\\', 55, 3, 7 },
	{ '^', 58, 3, 9 }
},
	lhand[20] =		/* Little hand positions */
{
	{ '^', 0, 4, 11 },
	{ '^', 2, 4, 13 },
	{ '7', 5, 4, 14 },
	{ '>', 7, 4, 15 },
	{ '>', 12, 5, 16 },

	{ '>', 15, 6, 16 },
	{ '>', 18, 7, 16 },
	{ '>', 23, 8, 15 },
	{ '\\', 26, 8, 14 },
	{ 'v', 27, 8, 13 },

	{ 'v', 30, 8, 11 },
	{ 'v', 33, 8, 9 },
	{ 'L', 35, 8, 8 },
	{ '<', 38, 8, 7 },
	{ '<', 42, 7, 6 },

	{ '<', 45, 6, 6 },
	{ '<', 48, 5, 6 },
	{ '<', 52, 4, 7 },
	{ '\\', 55, 4, 7 },
	{ '^', 58, 4, 9 }
},
	bhand_arm[20] =			/* The arm of the big hand */
{
	{ '|', 0, 4, 11 },
	{ '/', 2, 4, 12 },
	{ '/', 5, 4, 14 },
	{ '-', 8, 4, 16 },
	{ '-', 12, 5, 17 },

	{ '-', 15, 6, 17 },
	{ '-', 18, 7, 17 },
	{ '_', 23, 7, 16 },
	{ '\\', 26, 8, 14 },
	{ '\\', 28, 8, 12 },

	{ '|', 30, 8, 11 },
	{ '/', 32, 8, 10 },
	{ '/', 35, 8, 8 },
	{ ' ', 38, 0, 0 },	/* No way to do this so it looks good */
	{ '-', 42, 7, 5 },

	{ '-', 45, 6, 5 },
	{ '-', 48, 5, 5 },
	{ '_', 52, 4, 6 },
	{ '\\', 55, 4, 8 },
	{ '\\', 58, 4, 10 }
};
	/*
	Minute hand:
	  ___________________
	 /                   \
	/    11    12    1    \
	|      \ ^ ^ ^ 7      |
	| 10 \_ \ \|/ / -7  2 |
	|   <-           ->   |
	| 9 <-     .     -> 3 |
	|   <-          _->   |
	| 8  L  / /|\ \  \  4 |
	|      L v v v \      |
	\    7     6     5    /
	 \___________________/

	Hour hand:
	  ___________________
	 /                   \
	/    11    12    1    \
	|                     |
	| 10   <\^ ^ ^7>    2 |
	|     <         >     |
	| 9   <    .    >   3 |
	|     <         >     |
	| 8    <Lv v v\>    4 |
	|                     |
	\    7     6     5    /
	 \___________________/
	*/

#ifdef	hpux
#define SYSV
#endif

#ifndef	SYSV
#include <sys/time.h>
#else
#include <time.h>
#endif

main()
{
	long		x;
	struct	tm	*T;
	char		**f;

	time(&x);
	T = localtime(&x);

	if (T->tm_hour >= 12)
		T->tm_hour -= 12;

	mark(bhand_arm, T->tm_min);
	mark(bhand, T->tm_min);
	mark(lhand, T->tm_hour*5 + 2 + (T->tm_min+6)/12);
	for (f = face; *f; f++)
		printf("%s\n", *f);

	printf("         %2d:%02d\n", T->tm_hour ? T->tm_hour : 12, T->tm_min);

	return 0;
}

mark(hands, pos)
struct	hand	*hands;
{
	register i;

	for (i = 19; i > 0; i--)
		if (pos >= hands[i].div)
			break;

	return face[hands[i].line][hands[i].col] = hands[i].c;
}
