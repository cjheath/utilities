/*
 *	Build the postcode database and the postcode number index.
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 */
#include	<stdio.h>

#define	EXTERN	

#include	"pc.h"

#define	LOWPC	2000		/* Least and greatest postcodes. */
#define	HIGHPC	8000

long	last[HIGHPC-LOWPC] = { -1, -1 };

char	line[80];

main()
{
	register long	*lp;
	long		r;
	int		pc;
	long		add;

	pcsetname();

	/*
	 *	Create our output files.
	 */
	if ((fi = creat(PCINDEX, 0666)) < 0
	 || close(fi) < 0
	 || (fi = open(PCINDEX, 2)) < 0)
	{
		perror(PCINDEX);
		exit(1);
	}

	if ((fd = creat(PCFILE, 0666)) < 0
	 || close(fd) < 0
	 || (fd = open(PCFILE, 2)) < 0)
	{
		perror(PCFILE);
		unlink(PCINDEX);
		exit(1);
	}

	/*
	 *	Open the formatted postcodes file.
	 */
	if (freopen("postcode.r", "r", stdin) == NULL)
	{
		perror("postcode.r");
		exit(1);
	}

	for (lp = last; lp < last+HIGHPC-LOWPC; *lp++ = -1L)
		;

	while (gets(line) == line)
	{
		pc = atoi(line);

		if (pc < LOWPC || pc > HIGHPC)
		{
			printf("Illegal postcode %d %s\n", pc, line+4);
			continue;
		}

		if ((add = last[pc-LOWPC]) == -1)
		{
			/*
			 *	Add new index entry.
			 */
			add = pcaddrec(-1L, pc, line+4);
			last[pc-LOWPC] = add;
			pcadd(pc, add);		/* Add pc index entry */
		}
		else
		{
			/*
			 *	Link to previous index entry.
			 */
			r = pcaddrec(-1L, pc, line+4);
			pclink(add, last[pc-LOWPC] = r, pc);
		}
	}
	close(fi);
	close(fd);
	exit(0);
}
