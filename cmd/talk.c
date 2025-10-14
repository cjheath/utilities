/*
 *	Experimental talk program.
 *	Creates file /tmp/talk.username for my kb to talk to.
 *	Opens files /tmp/talk.otherusers when they exist.
 *	If not tells the users that someone wants to talk
 *	and waits.
 *
 *	Author: Clifford Heath, Hewlett Packard Australian Software Operation.
 *		(uucp, mail: [hpfcla!]hpausla!cjh, ACSnet: cjh@hpausla.oz)
 *
 *	Works ok on HP terminals, but needs to use terminfo.
 */
static char *rcsid = "$Header: talk.c,v 1.1 87/03/18 12:19:22 cjh Exp $";

#include	<stdio.h>
#include	<signal.h>
#include	<termio.h>
#include	<time.h>

#define	USERS 8

char	*to[USERS];		/* User names */
int	nto;			/* Number of other talkers */
char	tmpfiles[USERS][30];	/* /tmp files for other users */
int	tfds[USERS];		/* File Descriptors for the temp files */
int	lpu;			/* Lines of screen per user */
int	row, col;
int	urow[USERS], ucol[USERS];	/* Where each users cursors are */
int	minur[USERS], maxur[USERS];	/* Min and max user rows */
int	child;

void	reader();
extern	int	errno;

struct	termio	tty, otty;
terminate()
{
	pos(23, 0);
	ioctl(0, TCSETAW, &otty);
	unlink(tmpfiles[0]);
	exit(0);
}

/*
void	trace();
 */


main(argc, argv)
char	**argv;
{
	char	*ap;
	char	*getlogin();

	signal(SIGTERM, terminate);
	signal(SIGINT, terminate);
	ioctl(0, TCGETA, &tty);
	otty = tty;
	setbuf(stdout, NULL);

	to[nto++] = getlogin();

	while (--argc)
	{
		ap = *++argv;
		if (*ap == '-')
		{
			while (*++ap != '\0')
				switch(*ap)
				{
				default:
					fatal("Invalid option %c\n", *ap);
				}
		}
		else
		{
			if (strcmp(ap, "to") == 0)
				continue;
			to[nto++] = ap;
		}
	}
	mktmps();
	tellothers();
	reader();
	screen();
	talk();
	fatal("");
}

talk()
{
	register i;
	register r;
	char	buf[81];

	while (nto > 0)
	{
		for (i = 0; i < nto; i++)
		{
			if (tfds[i] < 0)
			{
				/* See if user has joined us yet */
				if ((tfds[i] = open(tmpfiles[i], 0)) < 0)
					/*
					trace("%s still not there\n", to[i]);
				else
					trace("%s arrived\n", to[i]);
					 */
					;
			}

			if (tfds[i] >= 0)
			{
				r = read(tfds[i], buf, 80);
				if (r < 0)
				{
					/*
					trace("Read error %d on %d\n", errno,i);
					 */

					close(tfds[i]);
					tfds[i] = -1;
					continue;
				}
				if (r == 0)
					continue;
				buf[r] = '\0';

		/*
		trace("To %s(%d) put '%s'\n", to[i], i, buf);
		 */

				out_user(i, buf);
			}
		}
		delay(100);
	}
}

out_user(i, data)
char	*data;
{
	int	our;				/* Old user row */
	char	c;

	pos(urow[i], ucol[i]);

	while ((c = *data++) != '\0')
	{
		our = urow[i];		/* Notice when row changes */

		switch (c)
		{
		case '\4':		/* Control D */
			/* User i just quit */
			if (i == 0)
				fatal("");	/* From our terminal */
			else
				data = "\rOver and out.";
			break;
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
		case '\n':
			urow[i]++;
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
		{		/* Later, we'll scroll */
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

mktmps()
{
	register i;

	for (i = 0; i < nto; i++)
	{
		strcpy(tmpfiles[i], "/tmp/talk.");
		strcat(tmpfiles[i], to[i]);
	}
}

/*
 *	Go through the list informing any user whose temp files don't exist
 *	that someone wants to talk.
 */
tellothers()
{
	register i;

	umask(0);
	if ((tfds[0] = creat(tmpfiles[0], 0666)) < 0)
		fatal("Can't creat tempfile\n");
	close(tfds[0]);

	for (i = 0; i < nto; i++)
	{
		if ((tfds[i] = open(tmpfiles[i], 0)) < 0)
			tell(to[i], i);
	}
}

/*
 *	Use 'write' to ask user to respond using talk.
 */
tell(user, i)
char	*user;
{
	int	p[2];
	int	fd;
	char	buf[100];
	int	pid;
	register j;

	if (pipe(p) == -1)
		goto err;
	switch (pid = fork())
	{
	case -1:
	err:	fatal("Can't write\n");
		break;

	case 0:		/* Child */
		close(p[1]);
		close(0);
		dup(p[0]);
		close(p[0]);
		execlp("write", "write", user, (char *)0);
		_exit(0177);

	default:
		close(p[0]);
		write(p[1], "Please 'talk to", 15);
		for (j = 0; j < nto; j++)
			if (i != j)
			{
				write(p[1], " ", 1);
				write(p[1], to[j], strlen(to[j]));
			}
		write(p[1], "'\n", 2);
		close(p[1]);
		while (wait((int *)0) != pid)
			;
	}
}

void
reader()
{
	char	c;
	int	fd;
	int	ppid = getpid();

	tty.c_iflag &= ~(BRKINT|ICRNL|INLCR|IXOFF);
	tty.c_lflag &= ~(ICANON|ECHO);
	tty.c_oflag &= ~(ONLCR|OCRNL);
	tty.c_cc[VMIN] = tty.c_cc[VTIME] = 1;
	ioctl(0,TCSETAW,&tty);
	if (child = fork())
	{
		sleep(2);
		return;
	}
	for (fd = 0; fd < nto; fd++)
		if (tfds[fd] >= 0)
			close(tfds[fd]);
	fd = open(tmpfiles[0], 1);
	if (fd < 0)
	{
		printf("Can't reopen temp!\n");
		kill(ppid, SIGTERM);	/* Kill parent */
		write(fd, "\004", 1);
		unlink(tmpfiles[0]);
		exit(1);
	}

	while (read(0, &c, 1) == 1)
	{
		if (c == tty.c_cc[VEOF])
			break;
		if (c == tty.c_cc[VERASE])
			write(fd, "\b", 1);
		else
			write(fd, &c, 1);

		if (kill(ppid, 0) == -1)
			exit(0);
	}
	kill(ppid, SIGTERM);
	write(fd, "\004", 1);
	unlink(tmpfiles[0]);
	exit(0);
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
	if (child)
		kill(child, SIGTERM);
	unlink(tmpfiles[0]);
	exit(0);
}

screen()
{
	register i;

	clr();

	lpu = (24-nto+1) / nto;		/* Data lines per user */

	minur[0] = 0;
	maxur[0] = lpu-1;

	for (i = 1; i < nto; i++)
	{
		urow[i] =
		minur[i] = maxur[i-1]+2;
		maxur[i] = minur[i]+lpu-1;
		ucol[i] = 0;
	}

	for (i = 1; i < nto; i++)
	{
		pos(minur[i]-1, 0);
		printf("-------------------------------------------------------------------------------\r%s \r", to[i]);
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
