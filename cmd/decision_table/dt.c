/*
 *	Decision table checker
 *
 */
#include	<stdio.h>
#include	<ctype.h>

#define	MAX_QNS		8
#define	MAX_ANAME	40

#define	MAX_ACT		(1<<MAX_QNS)
#define	YES		1
#define	NO		2
#define	X		3

char	actions[MAX_ACT][MAX_ANAME+1];
char	actno[MAX_ACT];
int	qns = 0;
char	*btoq();
int	line;
int	errors;

main(argc, argv)
char	**argv;
{
	char	buf[1024];

	while (gets(buf))
	{
		line++;
		if (!grok(buf))
		{
			errors++;
			fprintf(stderr, "%s\n", buf);
		}
	}
	empty();		/* Check for empty actions */
	if (!errors)
		ccode();
	exit(errors == 0);
}

grok(buf)
char	*buf;	
{
	char	aname[MAX_ANAME+1];
	char	*an = aname;
	int	ynx[MAX_QNS];
	register i;

	for (i = 0; i < MAX_QNS; i++)
		ynx[i] = 0;

	while (isspace(*buf))
		buf++;
	if (*buf == '\0' || *buf == '#')	/* Comment or blank */
		return 1;

	/*
	 *	Get action name.
	 */
	while (!isspace(*buf))
		*an++ = *buf++;
	*an = '\0';

	/*
	 *	Get Yes/No/X or 1/0/X flags.
	 */
	for (i = 0; i < MAX_QNS && (!qns || i < qns); i++, buf++)
	{
		while (isspace(*buf))
			buf++;
		if (*buf == '#')
			break;
		if (*buf == 'y' || *buf == 'Y' || *buf == '1')
			ynx[i] = YES;
		else if (*buf == 'n' || *buf == 'N' || *buf == '0')
			ynx[i] = NO;
		else if (*buf == 'X' || *buf == 'x')
			ynx[i] = X;
		else if (qns == 0)
			break;
	}

	if (qns == 0)
		qns = i;

	if (i != qns)
	{
		fprintf(stderr, "Insufficient answers on line %d, line ignored:\n",line);
		errors++;
		return 0;
	}

	if (i == 0)
	{
		fprintf(stderr, "No answers on line %d, line ignored:\n", line);
		errors++;
		return 0;
	}

	combine(aname, ynx);
	return 1;
}

combine(name, ynx)
char	*name;
int	ynx[MAX_QNS];
{
	register	b, i, n, xes, m;
	int		fixed = 0;
	int		shift[MAX_QNS];

	/*
	 *	Find all X's
	 */
	for (xes = i = 0; i < qns; i++)
	{
		/*
		 *	Accumulate the fixed parts.
		 */
		fixed <<= 1;
		if (ynx[i] == YES)
			fixed |= 01;

		/*
		 *	Remember where the variable parts are.
		 */
		if (ynx[i] == X)
			shift[xes++] = qns-i-1;
	}

	n = 01<<xes;		/* n is the number of answers matched here */

	/*
	fprintf(stderr, "%s hits %d slots from %s\n", name, n, btoq(fixed));
	 */

	for (b = 0; b < n; b++)
	{
		/*
		 *	Generate the answer pattern, m.
		 */
		m = fixed;
		for (i = 0; i < xes; i++)
			if (b & (01<<i))
				m |= 01 << shift[i];

		/*
		fprintf(stderr, "%s hits %s\n", name, btoq(m));
		 */

		/*
		 *	If there is a different action already, complain.
		 */
		if (strlen(actions[m]) && strcmp(actions[m], name))
		{
			errors++;
			fprintf(stderr,
				"Clash between %s and %s at %s, line %d\n",
				actions[m],
				name,
				btoq(m),
				line
			);
			continue;
		}

		strcpy(actions[m], name);
	}
}

empty()
{
	register n, i;

	for (i = 0, n = 01<<qns; i < n; i++)
		if (strlen(actions[i]) == 0)
		{
			errors++;
			fprintf(stderr, "Answer has no action: %s\n", btoq(i));
		}
}

char *
btoq(n)
int	n;
{
	register i, m, x;
	static	char	ynx[MAX_QNS+1];

	for (i = 0, m = 01<<(qns-1), x = 0; i < qns; i++, m >>= 1)
		ynx[x++] = (n & m) ? 'Y' : 'N';
	ynx[x] = '\0';
	return ynx;
}

ccode()
{
	register	i, j, m;

#ifdef	ENUM
	/*
	 *	Output enumerated type.
	 */
	printf("enum {\n");
	m = 01 << qns;
	for (i = 0; i < m; i++)
	{
		for (j = 0; j < i; j++)
			if (strcmp(actions[i], actions[j]) == 0)
			{
				actno[i] = j;
				goto continue2;
			}
		actno[i] = i;
		printf("\t%s,\n", actions[i]);
	continue2:
		;
	}
	printf("};\n");

#else

	/*
	 *	Output #defines
	 */
	m = 01 << qns;
	for (i = 0; i < m; i++)
	{
		for (j = 0; j < i; j++)
			if (strcmp(actions[i], actions[j]) == 0)
			{
				actno[i] = j;
				goto continue2;
			}

		/*
		 *	For all distinct actions, put out a #define.
		 */
		actno[i] = i;
		printf("#define\t%-15s %d\n", actions[i], actno[i]);
	continue2:
		;
	}
	printf("\n");
#endif

	/*
	 *	Output table definition.
	 */
#if	MAX_QNS	<= 8
	printf("char");
#else
	printf("short");
#endif
	printf("\tDECIDE[] = {\n");
	for (i = 0; i < m; )
	{
		printf("%8s", actions[i]);
		printf(++i%8 ? "," : ",\n");
	}
	if (i)
		printf("\n");
	printf("};\n");
}
