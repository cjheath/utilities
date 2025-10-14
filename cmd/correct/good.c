/*
 *	Detect spelling errors
 */
static char *rcsid = "$Header: good.c,v 1.2 87/04/10 12:50:48 cjh Exp $";

#include	<sys/types.h>
#include	<sys/stat.h>
#include	<stdio.h>

#ifndef	SPELL_FILE
#define	SPELL_FILE	"hash"
#endif

char		*htab;
unsigned long	hval;
long		size;		/* Size in bits */
long		bsize;		/* Size in bytes */
int		added;

char		*malloc();

main(argc, argv)
char	**argv;
{
	char	word[80];

	init();

	while (gets(word))
		if (good(word))
			puts(word);

	exit(0);
}

init()
{
	register	fd;
	struct stat	sb;

	if ((fd = open(SPELL_FILE, 0)) < 0 || fstat(fd, &sb) < 0)
	{
		perror(SPELL_FILE);
		exit(1);
	}

	bsize = sb.st_size - sizeof(size);
	if ((htab = malloc(bsize)) == 0)
	{
		fprintf(stderr, "Can't get memory\n");
		exit(1);
	}

	if (read(fd, &size, sizeof(size)) != sizeof(size)
	 || read(fd, htab, bsize) != bsize)
	{
		perror(SPELL_FILE);
		exit(1);
	}
}

#include	"hash.c"
