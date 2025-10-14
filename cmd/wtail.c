/*
 *	wtail: Tail -f up to 8 files in scrolling windows
 */
#include	"rcsid.h"
RCSID("$Header: /Users/cjh/src/dormant/cmd/RCS/wtail.c,v 1.1 1987/03/18 12:21:59 cjh Exp cjh $")

#include	<sys/types.h>
#include	<sys/stat.h>
#include	<stdio.h>
#include	<signal.h>
#include	<termio.h>
#include	<time.h>

#define	FILES 8

int	nfiles;				/* Number of files */
char	*files[FILES];			/* File names */
int	fds[FILES];			/* File descriptors */
int	l_per_f;			/* Lines of screen per window */
int	row, col;			/* Actual cursor row and col */
int	urow[FILES], ucol[FILES];	/* Where each windows cursors are */
int	minur[FILES], maxur[FILES];	/* Min and max window rows */

extern	int	errno;

struct	termio	tty, otty;
terminate()
{
	pos(23, 0);
	ioctl(0,TCSETAW,&otty);
	exit(0);
}

main(argc, argv)
char	**argv;
{
	char	*ap;
	char	*getlogin();

	signal(SIGTERM, terminate);
	signal(SIGINT, terminate);
	ioctl(0, TCGETA, &tty);
	otty = tty;
	tty.c_iflag &= ~(BRKINT|ICRNL|INLCR|IXOFF);
	tty.c_lflag &= ~(ICANON|ECHO);
	tty.c_oflag &= ~(ONLCR|OCRNL);
	tty.c_cc[VMIN] = tty.c_cc[VTIME] = 1;
	ioctl(0,TCSETAW,&tty);
	setbuf(stdout, NULL);

	while (--argc)
	{
		ap = *++argv;
		if (*ap == '-' && ap[1] != '\0')
		{
			while (*++ap != '\0')
				switch(*ap)
				{
				default:
					fatal("Invalid option %c\n", *ap);
				}
		}
		else if (nfiles < FILES)
			files[nfiles++] = ap;
		else
			printf("Too many files\n");
	}
	draw_screen();
	tail();
	fatal("");
}

tail()
{
	register	i, r;
	char		buf[257];
	struct	stat	sb;

	for (i = 0; i < nfiles; i++)
		fds[i] = -1;

	while (nfiles > 0)
	{
		for (i = 0; i < nfiles; i++)
		{
			if (fds[i] == -1)
			{
				/* See if file exists yet */
				if (strcmp("-", files[i]) == 0)
					fds[i] = 0;
				else
					fds[i] = open(files[i], 0);
				if (fds[i] >= 0
				 && fstat(fds[i], &sb) == 0
				 && (sb.st_mode&S_IFMT) != S_IFREG)
				{
					out_win(i, "Not a regular file");
					fds[i] = -2;	/* Don't try again */
				}
			}

			if (fds[i] >= 0)
			{
				r = read(fds[i], buf, 256);
				if (r < 0)
				{
					out_win(i, "\nRead error");
					close(fds[i]);
					fds[i] = -2;
					continue;
				}
				if (r == 0)
					continue;
				buf[r] = '\0';

				out_win(i, buf);
			}
		}
		delay(100);
	}
}

out_win(i, data)
char	*data;
{
	int	our;				/* Old window row */
	char	c;

	pos(urow[i], ucol[i]);

	while ((c = *data++) != '\0')
	{
		our = urow[i];		/* Notice when row changes */

		switch (c)
		{
		case '\b':
			if (ucol[i])
			{
				write(1, "\b \b", 3);
				ucol[i]--;
				col--;
			}
			break;
		case '\r':
			ucol[i] = 0;
			break;
		case '\n':
			urow[i]++;
			ucol[i] = 0;
			break;
		case '\33':		/* Throw away escapes! */
			break;
		default:
			write(1, &c, 1);
			ucol[i]++;
			col++;
			break;
		}

		/*
		 *	Line wrap ?
		 */
		if (ucol[i] == 80)
			ucol[i] = 0, urow[i]++, row++, col = 0;

		/*
		 *	Screen wrap ?
		 */
		if (urow[i] > maxur[i])
		{
			/* scroll the window */
			urow[i] = minur[i];
			pos(urow[i], 0);
			dl();
			pos(maxur[i], 0);
			il();
			pos(urow[i] = maxur[i], ucol[i]);
		}

		pos(urow[i], ucol[i]);

		if (urow[i] != our)
			clrl();		/* We are on a new line */
	}
}

fatal(s)
char	*s;
{
	pos(23, 0);
	ioctl(0,TCSETAW,&otty);
	if (s != NULL && *s != '\0')
	{
		puts(s);
		exit(1);
	}
	exit(0);
}

draw_screen()
{
	register i;

	clr();

	l_per_f = (24-nfiles) / nfiles;		/* Data lines per file */

	for (i = 0; i < nfiles; i++)
	{
		urow[i] = minur[i] = (l_per_f+1)*i + 1;
		maxur[i] = minur[i]+l_per_f-1;
		ucol[i] = 0;
	}

	for (i = 0; i < nfiles; i++)
	{
		pos(minur[i]-1, 0);
		printf("-------------------------------------------------------------------------------\r%s \r", files[i]);
	}
}

pos(r, c)
{
	if (r == 0 && c == 0)
		printf("\33h"), row = col = 0;
	while (row < r)		/* Get down! */
		printf("\33B"), row++;
	while (row > r)		/* Get back up again! */
		printf("\33A"), row--;
	if (c < col/2)
		printf("\r"), col = 0;
	while (col < c)
		printf("\33C"), col++;
	while (col > c)
		printf("\33D"), col--;
}

clr()
{
	pos(0, 0);
	printf("\33J");
}

clrl()
{
	int	c = col;

	pos(row, 0);
	printf("\33K");
	pos(row, c);
}

dl()
{
	printf("\33M");
}

il()
{
	printf("\33L");
}

/*
void
trace(a,b,c,d,e,f,g)
{
	static	FILE	*fp = NULL;
	char	*tf = "trace0";

	if (fp == NULL)
	{
		tf[5] = getpid()%26 + 'A';
		fp = fopen(tf, "w");
	}
	if (fp == NULL)
		return;
	fprintf(fp, a,b,c,d,e,f,g);
}
 */

delay(ms)
{
	static  struct  timeval time;

	time.tv_sec = ms/1000;
	time.tv_usec = ms%1000 * 1000;
	select(0, (long *)0, (long *)0, (long *)0, &time);
}
