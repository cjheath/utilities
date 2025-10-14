/* lwidth.c
 *
 *      Usage: lwidth [-[vv]nn] file [file ...]
 *
 *	check the width of lines in a file
 *	works for backspaces and returns but not for other funnies
 */

/***** things that need fixing sometime...
**
**  single arg format:
**	line numbers with egs
**	-nn should just give excess numbers
**	(should have to give -v to get actual lines)
**	maybe just give widths with those that are too long, not line nos
**	space after colon after number/name.
*/

#include        <stdio.h>
#include        <stdlib.h>

/* Verbose flag (print the lengths of longer lines) (and the actual lines too)
** and the length to watch out for.
*/
int		showem; 	/* first v  - show line		*/
int		showit; 	/* second v - and length	*/
int		onlysize;	/* third - for pmr		*/
int		trylen;		/* length to check for		*/

int		numbigger;
int		totnumbigger;

int		prtotals;	/* print totals/more than 1 file given */

int		totmaxlen;
int		totminlen;
long		totsum;
int		totlincnt;

char		line[512];

int		usestdin = 0;	/* if no cmd line args			*/

main(argc,argv)
int     argc;
char    **argv;
{
	FILE		*fp;
	int		c; /* for chars */
	int		maxlen, minlen;
	int		sum;
	int		lincnt;
	register int	llen;
	int		lptr, prevlen;

	/* Quick & messy option decoding
	*/
	if (argc > 1 && argv[1][0] == '-')
	{
		if (argv[1][1] == 'v')
		{
			showem++;
			argv[1]++;
		}
		if (argv[1][1] == 'v')
		{
			showit++;
			argv[1]++;
		}
		if (argv[1][1] == 'v')
		{
			onlysize++;
			showit = showem = 0;
			argv[1]++;
		}
		trylen = atoi(&argv[1][1]);
		if (!showem && trylen > 0)
			showem++;
		argc--;
		argv++;
	}

	/* No args means use stdin
	*/
	if (argc <= 1)
	{
		usestdin++;
		fp = stdin;
		argc++; /* hack! */
	}
	totsum =
	totlincnt =
	totmaxlen =
	totnumbigger = 0;
	totminlen = 10000;
	if (argc > 2)
	{
		prtotals++;
		printf("Min\tMax\tAvge\tFilename");
	}
	else
		printf("Min\tMax\tAvge");
	if (showem)
		printf("\t(# too long)\n");
	else
		printf("\n");
	while (--argc > 0)
	{
		argv++;
		sum = 0;
		lincnt = 0;
		maxlen = 0;
		numbigger = 0;
		minlen = 10000;
		if (!usestdin && (fp = fopen(argv[0], "r")) == NULL)
		{
			fprintf(stderr, "Can't read %s.\n", argv[0]);
			continue;
		}
		prevlen =
		llen = 0;
		while ((c = getc(fp)) != EOF)
		{
			if (c != '\n')
			{
				switch (c)
				{
				  case '\r':
					if (llen > prevlen)
						prevlen = llen;
					llen = 0;
					break;
				  case '\b':
					if (llen > prevlen)
						prevlen = llen;
					llen--;
					break;
				  case '\t':
					llen += 8 - (llen % 8);
					break;
				  default:
					llen++;
				}
				if (showem)
					line[lptr++] = c;
			}
			else
			{
				if (llen < prevlen)
					llen = prevlen;
				if (llen > maxlen)
					maxlen = llen;
				if (llen < minlen)
					minlen = llen;
				sum += llen;
				lincnt++;
				if (trylen > 0 && llen > trylen)
				{
					numbigger++;
					if (showem)
					{
						if (showit)
						{
							if (prtotals)
							  printf("%s %d:"
								  , argv[0]
								  , llen
							  );
							else
							  printf("%d:", llen);
						}
						else if (prtotals)
							printf("%s: ", argv[0]);
						line[lptr] = '\0';
						printf("%s\n", line);
					}
					if (onlysize)
						printf("%d\n", llen);
				}
				lptr =
				prevlen =
				llen = 0;
			}
		}
		fclose(fp);
		/* (Sorry:)
		*/
		if (prtotals)
			printf(
				trylen > 0
					? "%d\t%d\t%3.1f\t%s\t(%d)\n"
					: "%d\t%d\t%3.1f\t%s\n"
				, minlen
				, maxlen
				, (float)sum/lincnt
				, argv[0]
				, numbigger
			);
		else
			printf(
				trylen > 0
					? "%d\t%d\t%3.1f\t(%d)\n"
					: "%d\t%d\t%3.1f\n"
				, minlen
				, maxlen
				, (float)sum/lincnt
				, numbigger
			);
		totlincnt += lincnt;
		totsum += sum;
		totnumbigger += numbigger;
		if (maxlen > totmaxlen)
			totmaxlen = maxlen;
		if (minlen < totminlen)
			totminlen = minlen;
	}
	if (prtotals)
	{
		printf(
			"%d\t%d\t%ld\tOverall total\n"
			, totminlen
			, totmaxlen
			, totsum/totlincnt
		);
		if (numbigger > 0)
		{
			if (totnumbigger > 0)
				printf("%3d lines too long.\n", totnumbigger);
			else
				printf("No lines too long.\n");
		}
	}
	if (totnumbigger != 0)
		exit(1);
	else
		exit(0);
}

/* VARARGS */
error(s)
char    *s;
{
        if (s != 0)
		fprintf(stderr,"lwidth: %s\n", s);
	fprintf(stderr,"Usage: lwidth [-[vv]nn] file [file ...]\n");
        exit(1);
}
