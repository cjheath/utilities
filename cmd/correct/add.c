/*
 *	This program reads a list of words and hashes them.
 *	The words must only contain alpha characters and apostrophe.
 */
static char *rcsid = "$Header: add.c,v 1.4 87/11/05 11:31:34 cjh Exp $";

#include	<stdio.h>

#ifndef	SPELL_FILE
#define	SPELL_FILE	"hash"
#endif
#ifndef	HASHBITS
#define	HASHBITS	1048573L		/* prime before 2^20 */
#endif

char		word[80];
long		nw;
long		size = HASHBITS;
long		bsize;
char		*htab;
unsigned long	hval;
int		added;

main(argc, argv)
char	**argv;
{
	register tty = isatty(1);
	register fd = -1;
	long	osize;

	if (argc > 1)
		size = atol(argv[1]);

	/*
	 *	Get number of bytes required.
	 */
	bsize = (size+7)/8;

	if ((htab = calloc(bsize, (sizeof(char)))) == 0)
	{
		fprintf(stderr, "Can't get memory\n");
		exit(1);
	}

	if (strcmp(argv[0], "add") == 0
	 && (fd = open(SPELL_FILE, 2)) >= 0)
	{
		if (read(fd, &osize, sizeof(osize)) == sizeof(osize)
		 && osize == size
		 && read(fd, htab, bsize) != bsize)
		{
			perror(SPELL_FILE);
			exit(1);
		}
	}

	setbuf(stdout, NULL);

	for (nw = 0; gets(word); )
	{
		add(word);
		nw++;
		if (tty && nw % 500 == 0)
			printf("%ld\r", nw);
	}

	if (fd < 0 && (fd = creat(SPELL_FILE, 0666)) < 0
	 || write(fd, &size, sizeof(size)) != sizeof(size)
	 || write(fd, htab, bsize) != bsize)
	{
		perror(SPELL_FILE);
		exit(1);
	}
	exit(0);
}

#include	"hash.c"
