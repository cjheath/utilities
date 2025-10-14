/*
 * Program to generate booklet-formatted prints using HP PCL escape sequences.
 * Supports A5 and A6 formats, with pages in a conveniet order for printing double-sided
 * and laying up into booklet form with a centre stable. For A6, the A4 pages must be cut.
 *
 * Given paginated input, emits pages in the correct sequence and separated by PCL escape
 * sequences to cause a printer to produce the required output.
 */
#include	<stdio.h>

#define	MAXPAGES	1024
#define	LINESPERPAGE	66
#define	LEFT	0
#define	RIGHT	1
#define	LEFTB	2
#define	RIGHTB	3

#define	vline(x, y, length, thickness)	hline(x, y, thickness, length)
#define	hline(x, y, length, thickness)	printf("\033*p%dx%dY\033*c%da%db0P", \
						x, y, length, thickness)

char	*myname;
FILE	*tmp;
long	offset;
long	pageend[MAXPAGES];
int	pages = 0;
int	lines = 1;
char	*strrchr();

main(argc, argv)
char	**argv;
{
	register char	*ap;

	if (myname = strrchr(argv[0], '/'))
		myname++;
	else
		myname = argv[0];

	if (argc > 1)
	{
		for (--argc, ++argv; argc > 0; --argc, ++argv)
		{
			if (**argv != '-' || strlen(*argv) != 1)
			{
				scan(*argv);
				continue;
			}

			/* Process arguments */
			for (ap = *argv+1; *ap != '\0'; ap++)
				switch (*ap)
				{
				case 'b':	/* Booklet form */

				case 'v':	/* vertical order as in -4v */
				case 'V':	/* 132 lines vertical */

				case '2':	/* 2 per side */
				case '4':	/* 4 per side */
					break;
				}
		}
	}
	else
		scan("-");

	/*
	 *	Strip trailing blank pages.
	 */
	while (pages > 0 && pageend[pages] == pageend[pages-1])
		pages--;

	if (strchr(myname, '4'))
		output4();
	else
		output2();
}

scan(file)
char	*file;
{
	register int	c;
	FILE		*in;

	if (strcmp(file, "-") == 0)
		in = stdin;
	else if ((in = fopen(file, "r")) == NULL)
	{
		perror(file);
		return;
	}
	else
		scan(file);

	if (tmp == 0 && (tmp = tmpfile()) == 0)
		exit(1);

	pageend[pages++] = offset;
	for (; (c = getc(in)) != EOF; offset++)
	{
		switch (c)
		{
		case '\377':
			c = ' ';	/* Replace with space */
			break;

		case '\033':	/* strip out Esc 9 which clears horz margins */
			if ((c = getc(in)) == 9)
				continue;
			putc('\033', tmp);
			break;

		case '\014':
			pageend[pages++] = offset--;
			lines = 1;
			continue;	/* Don't store the form feed */

		case '\n':
			if (++lines > LINESPERPAGE)
			{
				pageend[pages++] = offset--;
				lines = 1;
				continue;	/* Don't store the line feed */
			}
			break;

		default:
			break;
		}

		putc(c, tmp);
	}
	pageend[pages] = offset;

	if (in != stdin)
		close(in);
}

#ifdef	DEBUG
dump()
{
	int	i;

	fprintf(stderr, "%d pages\n", pages);
	for (i = 0; i <= pages; i++)
		fprintf(stderr, "page %d ends at %d\n", i, pageend[i]);
}
#endif

output2()
{
	register int	sheet;
	int		sheets;

	if (tmp == 0)
		return;

	sheets = (pages+3) / 4;

	charset2();

	for (sheet = 0; sheet < sheets; sheet++)
	{
		bar2();

		putpage2(sheets*4-sheet*2, LEFT);
		putpage2(sheet*2+1, RIGHT);

		putc('\014', stdout);
		bar2();

		putpage2(sheet*2+2, LEFT);
		putpage2(sheets*4-sheet*2-1, RIGHT);

		putc('\014', stdout);
	}
}

charset2()
{
	fputs("\033&l0L\033&l3.52C", stdout);	/* off page eject set VMI */

	/*
	 *	landscape
	 *	       66 lines
	 *		  5.6/48 inch horizontal incr
	 *			font 16.7 cpi normal and bold.
	 */
	fputs("\033&l1o66f5.6c0L\033(s16.7H\033)s16.7h3B", stdout);
}

bar2()
{
	vline(1595, 0, 2500, 1);
	/*
	fputs("\033*p1595x0Y\033*c2a2500b0P", stdout);
	 */
}

putpage2(page, where)
int	page;
int	where;
{
	if (page > pages)
		return;

	if (where == LEFT)
		fputs("\033*p0x5Y\033&a4l87M", stdout);
	else
		fputs("\033*p1500x5Y\033&a200m93L", stdout);

	putpage(page);
}

output4()
{
	register int	sheet;
	int		sheets;
	int		centre;
	int		page;

	if (tmp == 0)
		return;

	sheets = (pages+7) / 8;
	centre = ((pages+3) / 4) * 2;	/* # of last page in first half */

	charset4();

	for (sheet = 0; sheet < sheets; sheet++)
	{
		/*
		 *	Front side.
		 */
		bars4();

		putpage4(centre*2-sheet*4, LEFT);
		putpage4(sheet*4+1, RIGHT);
		if ((page = centre*2-sheet*4-2) > centre)
			putpage4(page, LEFTB);
		if ((page = sheet*4+3) <= centre)
			putpage4(page, RIGHTB);

		/*
		 *	Back side.
		 */
		putc('\014', stdout);
		bars4();

		putpage4(sheet*4+2, LEFT);
		putpage4(centre*2-sheet*4-1, RIGHT);
		if ((page = sheet*4+4) <= centre)
			putpage4(page, LEFTB);
		if ((page = centre*2-sheet*4-3) > centre)
			putpage4(page, RIGHTB);

		putc('\014', stdout);
	}
}

charset4()
{
	fputs("\033&l0L\033&l3.52C", stdout);	/* off page eject set VMI */

	fputs("\033(0U\033)0U\033(s25H\033)s25h3B", stdout);
}

bars4()
{
	hline(0, 1500, 2400, 1);
	vline(1200, 0, 3000, 1);

	hline(0, 0, 2400, 1);
	hline(0, 3000, 2400, 1);

	/*
	vline(0, 0, 3000, 1);
	vline(2399, 0, 3000, 1);
	 */
}

putpage4(page, where)
int	page;
int	where;
{
	if (page > pages)
		return;

	switch (where)
	{
	case LEFT:
		fputs("\033*p0x10Y\033&a12l101M", stdout);
		break;

	case RIGHT:
		fputs("\033*p1200x10Y\033&a200m107L", stdout);
		break;

	case LEFTB:
		fputs("\033*p0x1570Y\033&a12l101M", stdout);
		break;

	case RIGHTB:
		fputs("\033*p1200x1570Y\033&a200m107L", stdout);
		break;
	}

	putpage(page);
}

putpage(page)
int	page;
{
	register int	c;
	long		pos;

	fseek(tmp, pos = pageend[page-1], 0);
	for (; pos < pageend[page]; pos++)
	{
		c = getc(tmp);
		if (c == '\n')
			putc('\r', stdout);
		putc(c, stdout);
	}
}
