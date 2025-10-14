/*
 *	xgrep, written by Clifford Heath.
 *
 *	Usage: xgrep [-viclnsexh] pattern [ file ... ]
 *		       v		print lines NOT matching.
 *		        i		ignore case.
 *		 	 c		give just a count of matching lines.
 *			  l		give just names of matching files.
 *			   n		give the line numbers.
 *			    s		be silent about errors.
 *			     e		handle a pattern starting with -.
 *	          	      xN	give context of N lines before and after
 *			       h	highlight selected text if $TERM useful
 *
 *	DEBUG is only applicable
 *	to oZ version of regex. Make sure to 
 *	compile regex.c with -DDEBUG as well.
 *
 */
#include	<stdio.h>

extern	char	*tgetstr();
extern	int	tputs();

#define		MAXLINE	10240		/* Up from what it was! */
#define		MAXXFLAG 20		/* Max context lines */

int		showname = 0;
int		lineno;
int		lastlno;		/* Last line actually output */
int		vflag, iflag, cflag, lflag, nflag, sflag, xflag, hflag;
char		str[MAXLINE];
char		samecase[MAXLINE];
int		matched = 0;		/* A line has matched */
char		(*sline)[MAXLINE];	/* Saved context lines */
char		*standout = (char*)0;
char		*standend = (char*)0;

void		usage();
static	void	grep();
void		showline();
char		*re_comp();
int		re_exec();
int		re_where(/* int tag, char** start_pp */);
static	int	line();
void		get_term();

char		*malloc();
void		exit();
char		*strcpy();

main(argc,argv)
int	argc;
char	**argv;
{
	register char	*p;

	if (argc < 2)
		usage();

	if (argv[1][0] == '-')
	{
		argc--, argv++;
		p = *argv+1;
		while (*p) switch (*p++)
		{
		case 'v': vflag++; break; /* Only non-matching lines */
		case 'i': iflag++; break; /* Ignore case distinction */
		case 'c': cflag++; break; /* Only output a count of matches */
		case 'l': lflag++; break; /* Only output filenames */
		case 'n': nflag++; break; /* Output line numbers */
		case 's': sflag++; break; /* No perror() call */
		case 'x':
			if ((xflag = atoi(p)) <= 0 || xflag > MAXXFLAG)
				xflag = 3;
			p = "";
			break;	  /* Real break */

		case 'h': hflag++; break; /* Highlight */

		case '\0':
		case 'e': break;	  /* No-op */
		default:
			/* Oops, it must be a pattern! */
			argc++, argv--;

			/* real grep would probably say
			usage();	/* but I don't want to. */

			break;
		}
	}

	if (argc < 2)	/* No pattern! */
		usage();

	/*
	 *	If you want the filename given for a single file,
	 *	use /dev/null as a file name!
	 */
	showname = argc > 3;

	if (lflag)
		showname = 0;
	if (lflag && cflag)
		usage();

	if (iflag)
	{
		/*
		 *	Convert pattern to lowercase.
		 */
		for (p = argv[1]; *p; p++)
			if (*p >= 'A' && *p <= 'Z')
				*p += 'a' - 'A';
	}

	if ((p = re_comp(argv[1])) != 0)
	{
		(void) fprintf(stderr, "\t%s: %s\n", p, argv[1]);
		exit(1);
	}
#ifdef DEBUG
	symbolic(argv[1]);
#endif
	if (xflag)
	{
		sline = (char (*)[MAXLINE])malloc((unsigned)(MAXLINE*xflag));
		if (sline == 0)
		{
			(void)fprintf(stderr, "No memory for context buffer\n");
			exit(1);
		}
	}

	if (hflag && !vflag)
		get_term();

	argv++;
	if (--argc == 1)
		grep("-");
	else while (--argc > 0)
		grep(*++argv);
	if (!matched)
		exit(1);
	exit(0);	/* NOTREACHED */
}

void
usage()
{
	(void) fprintf(stderr, "Usage: grep [-viclnse] pattern [ file ... ]\n");
	exit(1); 
}

static void
grep(name)
char	*name;
{
	register int	countdown = 0;
	register int	n;
	static	int	firstx = 0;
	register int	count = 0;
	FILE		*fp;

	lastlno = -1;
	lineno = 0;
	if (strcmp(name, "-") == 0)
		fp = stdin;
	else if ((fp = fopen(name, "r")) == NULL)
	{
		if (!sflag)
			perror(name);
		return;
	}

	while (line(fp) != -1)
	{
		matched = 0;
		if (re_exec(str) ^ vflag)
		{
			matched = 1;
			count++;
			if (cflag)
				continue;
			if (lflag)
			{
				(void)printf("%s\n", name);
				break;
			}
		}

		if (matched)
		{
			if (countdown)
			{
				/*
				 *	We have xflag on already,
				 *	and now there's another match.
				 */
				countdown = xflag;
			}
			else if (xflag)
			{
				/*
				 *	Dump the saved lines.
				 */
				n = lineno-xflag;
				if (n < 1)
					n = 1;

				if (firstx && lastlno+1 < n)
				{
					/*
					 *	Put out a divider.
					 */
					(void)printf("---\n");
				}
				if (lastlno+1 > n)
					n = lastlno+1;
				firstx = 1;

				while (n < lineno)
				{
					showline(name, n, sline[n%xflag], 0);
					n++;
				}
				countdown = xflag;
			}
			showline(name, lineno, iflag ? samecase : str, 1);
		}
		else if (countdown > 0)
		{		/* Still counting down context lines */
			countdown--;
			showline(name, lineno, iflag ? samecase : str, 0);
		}

	}
	if (fp != stdin)
		(void) fclose(fp);

	if (cflag)
	{
		if (showname)
			(void)printf("%s:", name);
		(void)printf("%d\n", count);
	}
}

/* putchar as a function, for tputs */
int
fputchar(c)
int c;
{
	return putchar(c);
}

void
showline(name, lno, lbuf, highlight)
char	*name;
int	lno;
char	*lbuf;
int	highlight;
{
	lastlno = lno;
	if (showname)
		(void)printf("%s:", name);

	if (nflag)
		(void)printf("%d:", lno);

	if (highlight && standout)
	{
		int	shown;
		char	*sp = str;
		char	*lb = lbuf;

		do {
			shown = show_current_match(sp, lb);
			lb += shown;
		} while (re_exec(sp += shown));
		(void)printf("%s\n", lb);
	}
	else
		(void)printf("%s\n", lbuf);
}

show_current_match(sp, lb)
char*	sp;
char*	lb;
{
	int	size;
	char*	start;

	size = re_where(0, &start);

	(void)printf("%.*s", start-sp, lb);
	tputs(standout, 1, fputchar);
	(void)printf("%.*s", size, lb+(start-sp));
	tputs(standend, 1, fputchar);

	return (start-sp)+size;
}

/*
 *	Read a line, generating a case converted copy if necessary (-i flag)
 *
 *	In xflag, save last line for context.
 *	Line 1 gets saved at sline[1], 2 at sline[2] etc.
 */
static int
line(fp)
register FILE	*fp;
{
	register int c;
	register char *s = str, *t = samecase;

	if (iflag)		/* Do the if outside the loop for speed */
	{
		if (xflag)
			(void) strcpy(sline[lineno%xflag], samecase);

		while ((c = getc(fp)) != '\n' && c != EOF && s < str+MAXLINE)
		{
			*t++ = c;

			/* Convert to lower case. */
			if (c >= 'A' && c <= 'Z')
				c += 'a' - 'A';
			*s++ = c;
		}
	}
	else
	{
		if (xflag)
			(void) strcpy(sline[lineno%xflag], str);

		while ((c = getc(fp)) != '\n' && c != EOF && s < str+MAXLINE)
			*s++ = c;
	}

	if (c != '\n')
	{
		if (c == EOF)
			/* Delete this line if you want this warning
			(void) fprintf(stderr, "Missing newline at EOF\n")/**/;
		else
			(void) fprintf(stderr, "Line too long\n");
		return -1;
	}
	*s = (char) 0;
	*t = (char) 0;
	return (++lineno);
}

void
get_term()
{
	char		termbuf[1024];
	char		*sp;
	static	char	sbuf[150];
	char		*getenv();

	/*
	 * Find out what kind of terminal this is.
	 */
	if (tgetent(termbuf, getenv("TERM")) <= 0)
		return;

	sp = sbuf;
	standout = tgetstr("so", &sp);
	standend = tgetstr("se", &sp);
	if (standout == 0 || standend == 0)
	{
		standout = tgetstr("uo", &sp);
		standend = tgetstr("ue", &sp);
	}
	if (standout == 0 || standend == 0)
		standout = standend = 0;	/* Both or none! */
}
