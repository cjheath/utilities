/*
 *	Build the postcode name index from the built postcode database.
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 */
#include	<stdio.h>

#define		EXTERN
#include	"pc.h"

#ifdef	DEBUG
#define	db(x)	printf x
#else
#define	db(x)
#endif

int	ni;
int	out = 1;
short	off;

main()
{
	char		data[100];
	register char	*op;
	register int	c;
	int		t;
	short		o;

	pcsetname();

	/*
	 *	Open the database file and create the name index file.
	 */
	if ((fd = open(PCFILE, 0)) < 0)
	{
		perror(PCFILE);
		exit(1);
	}

	if ((ni = creat(PCNAMEI, 0666)) < 0)
	{
		perror(PCNAMEI);
		exit(1);
	}

	/*
	 *	Read entire postcode file
	 */
	for (;;)
	{
		t = out;		/* Save the out flag */
		gc();
		o = off;		/* Remember the offset */
		gc(); gc(); gc();	/* Throw away junk */

		/*
		 *	Unpack the place name into 'data'.
		 *	The eighth bit set (0x80) indicates end of name.
		 */
		op = data;
		while (((c = gc())&0x80) == 0)
			*op++ = c;
		*op++ = c & 0x7F;

		/*
		 *	Pad 'data' with nulls.
		 */
		do
			*op++ = '\0';
		while (op < data+10);

		if (t)
		{
			/*
			 *	Time to write out an index entry.
			 */
			db(("%.10s %d\n", data, o));
			write(ni, data, 10);	/* First 10 chars of name */
			write(ni, &o, 2);	/* Offset in 512-byte block */
			out = 0;
		}
	}
	exit(0);	/* NOTREACHED */
}

/*
 *	Buffered character read.
 *	Each half K, the "out" flag is set to cause an index entry to be dumped.
 *
 *	Goodness knows why I didn't just use stdio....
 */
int
gc()
{
	static	char	buf[512];
	static char *bp = buf+513;
	static char *e = buf+512;

	if (bp >= e)
	{
		e = buf + read(fd, buf, 512);
		bp = buf;
		out++;
	}
	if (e == buf || (e != buf+512 && out == 0))
	{
		close(ni);
		exit(0);
	}
	off = bp-buf;
	return *bp++ & 0xFF;
}
