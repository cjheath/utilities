/*
 *	Randomize lines of a file.
 *	Useful for producing an unsorted file from a sorted file.
 *	Usage: unsort file
 *		or
 *	Usage: unsort <file
 *
 *	Author: Clifford Heath, Hewlett Packard Australian Software Operation.
 *	(uucp, mail: [[hplabs!]hpfcla!]hpausla!cjh, ACSnet: cjh@hpausla.oz)
 */
#include	<stdio.h>
#include	<stdlib.h>
#include	<unistd.h>
#include	<time.h>

#define	LSIZE	2048		/* Maximum line size handled */

long	*la;
long	nalloc;
long	nline;

FILE	*fp;
char	buf[LSIZE];
void	line(int a);
void	unsort();

int main(int argc, char** argv)
{
	long	a;

	if (argc > 2)
	{
		fprintf(stderr, "Usage: %s [<] file\n", argv[0]);
		exit(1);
	}

	if (argc > 1)
	{
		if (freopen(argv[1], "r", stdin) == NULL)
			perror(argv[1]), exit(1);
	}

	/*
	 *	If you're not on Sys5, comment this out.
	 *	It reduces the amount of data transfered
	 *	during the 2nd (random access) pass.
	 */
	setvbuf(stdin, NULL, _IOFBF, 128);	/* Most lines are short */

	if (fseek(stdin, 0L, 0) == -1)
		fprintf(stderr, "Can't %s a pipe\n", argv[0]), exit(1);

	while (a = ftell(stdin), fgets(buf, sizeof(buf), stdin))
		line(a);

	unsort();
	exit(0);
}

/*
 *	Add the address of a line to the table, reallocating space as necessary.
 */
void line(int a)
{
	if (!la)
	{
		/* printf("malloc 256\n"); */
		la = (long *)malloc(sizeof(long) * (nalloc = 256));
	}

	if (nline >= nalloc)
	{
		/* printf("realloc %ld more\n", nalloc); */
		la = (long *)realloc(la, sizeof(long)*nalloc*2);
		nalloc *= 2;
	}
	la[nline++] = a;
}

/*
 *	Randomize the table of line addresses and output the file.
 */
void unsort()
{
	register long	i, j, r, l;

	/*
	 *	Seed the random number generator.
	 */
	r = getpid();
	r ^= time((long *)0);

	/* Randomize every line by swapping it with another */
	for (i = 0; i < nline; i++)
	{
		r = r*1103515245L + 12345;

		/*
		 *	We don't use the low 3 bits, they're not very random.
		 *	Hence files should have less than 2^29 lines, anyhow
		 *	nobody has 2^31 bytes of memory for a table that big!
		 */
		j = ((r>>3)&0x1FFFFFFF) % nline;

		l = la[i];
		la[i] = la[j];
		la[j] = l;
	}

	for (i = 0; i < nline; i++)
	{
		if (la[i] != -1)
		{
			fseek(stdin, la[i], 0);
			fgets(buf, sizeof(buf), stdin);
			fputs(buf, stdout);
			la[i] = -1;
		}
	}
}
