/*
 *	New vw with multi screen support.
 *
 *	Clifford Heath.
 */
#include	<stdio.h>
#include	<ndir.h>
#include	<fcntl.h>
#include	<termio.h>
#include	<signal.h>
#include	<setjmp.h>
#include	<ctype.h>
#include	<sys/types.h>
#include	<sys/stat.h>
#include	<sys/ptyio.h>
#include	<time.h>
#include	<errno.h>
#include	<ctype.h>
#include	<string.h>

#define		MAXJOB		10
#define		PTYM_DIR	"/dev/ptym/"	/* directory of master ptys */
#define 	PTYS_DIR	"/dev/pty/"	/* directory of slave ptys */
#define		MAX_PTYNAME	100		/* max size of pty names */
#define		BPI		32		/* Bits in an int */
#define		LINESIZE	256		/* Line buffer size */

typedef struct
{
	int	fd;
	int	pid;
	int	status;
	char	pty[DIRSIZ];		/* Pty name */
	char	cmd[LINESIZE];		/* Command */
}
	Job;

#define	C_CMD	0		/* Run a command in a window */
#define	C_EXIT	1		/* Exit, killing jobs */
#define	C_FG	2		/* Run current job */
#define	C_JOBS	3		/* List jobs */
#define	C_HELP	4		/* Help */
#define	C_NAME	5		/* Name a job something */
#define	C_NULL	6		/* No command */
#define	C_RUN	7		/* fg a job */
struct
{
	char	*text;
	int	c;
}
	cmds[] =
{
	{	"",	C_NULL },
	{	"exit",	C_EXIT },
	{	"fg",	C_FG },
	{	"jobs",	C_JOBS },
	{	"j",	C_JOBS },
	{	"help", C_HELP },
	{	"name", C_NAME },
};
#define	sa(a)	(sizeof(a)/sizeof((a)[0]))

Job		job[MAXJOB], *cj;
int		njob;
struct	termio	tty, raw, cooked;
int		broke;
int		helped;
char		*homedown;
#ifndef	USE_BREAK
#ifdef	VSWTCH
char		susp_char;
#endif
#endif
int		catchbreak();
int		funeral();
void		make_job();
char		*gets();
char		*getenv();

int		ologfd = -1, ilogfd = -1;

main(argc, argv)
int	argc;
char	**argv;
{
	register	c;
	register Job	*j;
	char		ch;
	char		cmd[LINESIZE];
	char		*cp, *ec;

	if (argc > 1 && strcmp(argv[1], "-log") == 0)
	{
		if ((ologfd = creat("vw.out", 0666)) < 0
		 || (ilogfd = creat("vw.in", 0666)) < 0)
		{
			perror("log file");
			exit(1);
		}
	}

	homedown = "\r\n";
	if ((cp = getenv("TERM")) && strncmp("hp", cp) == 0)
		homedown = "\033F";

	tty_init();
	cj = job;
	signal(SIGINT, catchbreak);
	signal(SIGCLD, funeral);

	for (;;)
	{
		printf("vw-: ");
		if (!gets(cmd))
		{
			c = C_EXIT;
			goto command;
		}
		for (cp = cmd; isspace(*cp); cp++)
			;
		for (ec = cp; *ec && !isspace(*ec); ec++)
			;
		if (*cp == '%')
		{
			if (isdigit(cp[1]))
			{
				c = C_RUN;
				j = job+cp[1]-'0';
			}
			else if (cp[1] == '+')
			{
				c = C_RUN;
				next_job(0);
				j = cj;
			}
			else
				c = C_NULL;
			goto command;
		}

		for (c = 0; c < sa(cmds); c++)
		{
			if (strncmp(cp, cmds[c].text, ec-cp) == 0)
			{
				c = cmds[c].c;
				goto command;
			}
		}
		c = C_CMD;

	command:
		switch (c)
		{
		case C_NULL:
		default:
			if (helped)
				break;
			helped = 1;

		case C_HELP:
			printf("help\n");
			printf("exit\n");
			printf("command\n");
			printf("jobs\n");
			printf("%+ next job\n");
			printf("fg\n");
			printf("%0-9 run job\n");
			break;

		case C_EXIT:
			kill_all();
			ioctl(0, TCSETAW, &tty);
			exit(0);

		case C_JOBS:		/* List active jobs */
			for (j = job; j < job+MAXJOB; j++)
			{
				if (j->pid == 0)
					continue;
				printf("[%d]\t%s\r\n", j-job, j->cmd);
			}
			break;

		case C_CMD:
			make_job(cmd);
			break;

		case C_NAME:
			if (cj->pid <= 0)
				break;
			printf("Job name: ");
			gets(cj->cmd);
			break;

		case C_FG:
			if (cj->pid > 0)
				run_job();
			break;

		case C_RUN:
			if (j->pid > 0)
			{
				cj = j;
				run_job();
			}
			else
				printf("No such job\n");
			break;
		}
	}
}

/*
 *	Initialize our terminal.
 */
tty_init()
{
	ioctl(0, TCGETA, &tty);

	cooked = tty;
#ifdef	USE_BREAK
	cooked.c_iflag |= BRKINT;
	cooked.c_lflag &= ~ISIG;
#else
	cooked.c_iflag &= ~BRKINT;
	cooked.c_lflag |= ISIG;
#endif

	raw = cooked;
	raw.c_iflag &= ~(IGNBRK|INLCR|ICRNL|IGNCR|IXOFF|IUCLC);
	raw.c_iflag |= ISTRIP|IXON;

	raw.c_oflag |= OPOST;
	raw.c_oflag &= ~(OLCUC | ONLCR | OCRNL | ONOCR | ONLRET);

	raw.c_lflag &= ~(ICANON | ECHO);

#ifndef	USE_BREAK
	raw.c_cc[VINTR] = '\032';	/* Control-Z */
#if defined(VSWTCH) && defined(CNSWTCH)
	susp_char = raw.c_cc[VSWTCH];
	raw.c_cc[VSWTCH] = CNSWTCH;
#endif
#endif
	raw.c_cc[VMIN] = 1;
	raw.c_cc[VTIME] = 0;

	ioctl(0, TCSETAW, &cooked);
}

char *
gets(buf)
char	*buf;
{
	register r;

	r = read(0, buf, LINESIZE);
	if (r <= 0)
		return 0;
	else
		buf[r-1] = '\0';
	return buf;
}

catchalarm()
{
	signal(SIGALRM, catchalarm);
}

catchbreak()
{
	signal(SIGINT, catchbreak);
	broke = 1;
}

/*
 *	We come here when a child dies.
 */
funeral()
{
	register Job	*j;
	int		status;
	int		pid;

	while ((pid = wait(&status)) < 0 && errno == EINTR)
		;
	for (j = job; pid > 0 && j < job+MAXJOB; j++)
	{
		if (j->pid == pid)
		{
			close(j->fd);
			if (j != cj)
				printf("job %d died\r\n", j-job);
			else
				broke = 1;
			j->status = status;
			kill(-j->pid, SIGHUP);
			j->fd = j->pid = 0;
			break;
		}
	}

	if (pid > 0 && j >= job+MAXJOB)
		printf("pid %d died?!\r\n", pid);

	signal(SIGCLD, funeral);
}

/*
 *	Set current job to next, if any.
 */
next_job(talk)
{
	register Job	*j;

	for (j = cj+1; j != cj; j = ((j >= job+MAXJOB) ? job : j+1))
		if (j->pid > 0)
			break;
	if (talk && cj != j)
		printf("[%d] ", j-job);
	cj = j;
}

/*
 *	Create a new job.
 */
void
make_job(cmd)
char	*cmd;
{
	register i, pid, fd;
	register Job	*j;
	char		*ptym;
	char		*binsh, *sh;
	char		slave[MAX_PTYNAME];
	int		failed = 0;

	/* Find a free slot */
	for (j = job; j < job+MAXJOB; j++)
		if (j->pid == 0)
			break;
	if (j > job+MAXJOB)
	{
		printf("Too many windows, limit is %d\r\n", MAXJOB);
		return;
	}

	/* Get a pty. */
#ifdef	O_NDELAY
	if ((j->fd = getpty(O_RDWR|O_NDELAY, &ptym)) <= 0)
#else
	if ((j->fd = getpty(O_RDWR, &ptym)) <= 0)
#endif
	{
		printf("No free pty's\r\n");
		return;
	}
	strcpy(j->pty, ptym);

	/* Get slave pty name */
	j->pty[0] = 't';
	strcpy(slave, PTYS_DIR);
	strcat(slave, j->pty);

	/* Check that slave can be opened */
	if ((fd = open(slave, O_RDWR)) < 0)
	{
		printf("Can't open slave pty: %!\r\n");
		return;
	}
	close(fd);

	if ((binsh = getenv("SHELL")) == NULL)
		binsh = "/bin/sh";
	if ((sh = strrchr(binsh, '/')) == NULL)
		sh = binsh;
	else
		sh++;

	if (cmd && *cmd)
		strcpy(j->cmd, cmd);
	else
		strcpy(j->cmd, sh);

	switch (j->pid = vfork())
	{
	case 0:			/* Child */
		break;

	case -1:		/* Fork failed */
		printf("Fork failed: %!\r\n");
		return;

	default:
		/* The next two lines depend on vfork behaviour */
		if (errno = failed)
		{
			close(j->fd);
			j->pid = j->fd = 0;
			printf("Exec failed: %!\r\n");
		}
		else
		{
			cj = j;
			run_job();
		}
		return;
	}

	/* Close all files. */
	for (i = 0; i < _NFILE; i++)
		close(i);

	/*
	 *	Open the slave pty so it becomes our controlling terminal.
	 */
	setpgrp();
	fd = open(slave, O_RDWR);
	dup(0);
	dup(0);

	ioctl(0, TCSETAW, &tty);

	if (cmd && *cmd)
		execl("/bin/sh", "sh", "-c", cmd);
	else
		execl(binsh, sh, 0);

	failed = errno;

	/* Use this if vfork behaviour doesn't work....
	*/
	printf("Exec failed: %!\r\n");		/* goes to PTY */

	_exit(1);
}


/*
 *	Run the current job.
 */
run_job()
{
	register r;
	int	rd[2];
#ifdef	O_NDELAY
	char	buf[256];
#else
	char	buf[1];
#endif

	ioctl(0, TCSETAW, &raw);
	printf("[%d]\t%s\r\n", cj-job, cj->cmd);

	broke = 0;
	while (!broke && cj->pid)
	{
		rd[0] = 01;
		rd[cj->fd/BPI] |= (01 << (cj->fd%BPI));
		r = select(
			cj->fd+1,
			rd,
			(int *)0,
			(int *)0,
			(struct timeval *)0
		);

		if (r < 0 && errno == EINTR)
			continue;

		if (r < 0)
		{
			printf("Select failed: %!\r\n");
			break;
		}

		holdsigs();	/* Hold off signals */

		if (rd[cj->fd/BPI] & (01 << (cj->fd%BPI)))
		{		/* Screen output ready */
			errno = 0;
			if ((r = read(cj->fd, buf, sizeof(buf))) < 0)
			{
				if (errno != EINTR)
					printf("Pty read failed: %!\r\n");
			}
			else if (r)
			{
				output(buf, r);
				if (ologfd >= 0)
					write(ologfd, buf, r);
			}
		}

		if (rd[0]&01)
		{		/* Keyboard input ready */
			errno = 0;
			if (read(0, buf, 1) == 1)
			{
				write(cj->fd, buf, 1);
				if (ilogfd >= 0)
					write(ilogfd, buf, 1);
			}
			else if (errno != EINTR)
				printf("Keyboard read failed: %!\r\n");
		}

		unholdsigs();	/* Let those signals roll on! */
	}

	status(cj);

	if (cj->pid <= 0)
		next_job(1);
	ioctl(0, TCSETAW, &cooked);
}

/*
 *	If the job has died, report exit status.
 *	Else report it stopped.
 */
status(j)
Job	*j;
{
	printf("%s[%d]\t", homedown, j-job);
	if (j->pid <= 0)
	{
		if ((j->status&0x7F) == 0x7F)
		{
			if (j->status&0x80)
				printf("Coredump(%3d)", (j->status>>8)&0xFF);
			else
				printf("Signal(%d)", (j->status>>8)&0xFF);
		}
		else if (j->status)
			printf("Done (%d)", (j->status>>8)&0xFF);
		else
			printf("Done\t");
	}
	else
		printf("Stopped\t");
	printf("\t%s\r\n", j->cmd);
}

/*
 *	Sigpause code. Hold off some signals until our terminal writes finish.
 */
static long		oldmask;
static int		holding = 0;
long			sigblock(), sigsetmask();
#define sigmask(sig) (1L << ((sig)-1))

holdsigs()
{
	if (holding)
		return;
	oldmask = sigblock(
#ifdef	SIGTSTP
			sigmask(SIGTSTP)|
#endif	SIGTSTP
			sigmask(SIGINT)|
			sigmask(SIGQUIT)|
			sigmask(SIGHUP)|
			sigmask(SIGTERM)|
			sigmask(SIGCLD)
		);
	holding++;
}

unholdsigs()
{
	if (! holding)
		return;
	sigsetmask(oldmask);
}

output(str, len)
char	*str;
int	len;
{
	if (write(1, str, len) < 0)
		if (errno == EINTR)
			printf("How did my write get interrupted???\r\n");
		else
			printf("Terminal write error: %!\r\n");
}

/*
 *	Send all jobs a HUP signal.
 */
kill_all()
{
	register	pid;
	int		status;

	signal(SIGCLD, SIG_DFL);
	for (cj = job; cj < job+MAXJOB; cj++)
	{
		if (cj->pid > 0
		 && kill(-cj->pid, SIGHUP) < 0)
			printf("kill failed pgrp %d: %!\r\n", cj->pid);

	}

	/*
	 *	Wait for the processes to die.
	 */
	signal(SIGALRM, catchalarm);
	alarm(3);
	while (pid = wait((int *)0))
	{
		if (pid < 0)
			break;

		/* Find the job that died */
		for (cj = job; cj < job+MAXJOB; cj++)
		{
			if (cj->pid != pid)
				continue;
			close(cj->fd);
			cj->fd = cj->pid = 0;
			printf("Job %d killed\r\n", cj-job);
		}
	}
	alarm(0);
	signal(SIGALRM, SIG_DFL);

	/*
	 *	Violently kill any processes that didn't die.
	 */
	status = 0;
	for (cj = job; cj < job+MAXJOB; cj++)
	{
		if (cj->pid <= 0)
			continue;
		if (kill(-cj->pid, SIGKILL) < 0)
			printf("kill -9 failed pgrp %!\r\n", cj->pid);
		else
		{
			printf("Murdering job %d\r\n", cj-job);
			status = 1;
		}
	}
	if (status)
		sleep(1);

	signal(SIGCLD, funeral);
}

/*
 *	Routine to fetch (the next available) pty
 *
 *	This routine will walk thru the PTYM_DIR directory opening
 *	up master ptys until it succeeds or runs out of ptys.
 *
 *	We will return the name of the master & slave to the caller,
 *	and return the fdes of the master.
 *
 *	RETURNS	<0    - error.  Reason in errno.  If errno == 0,
 *			either ran out of memory or ptys.
 *		>=0   - fdes of master
 *
 *	AUTHOR	Bruce Erickson
 *		Braindamage repaired by Clifford Heath.
 */
getpty(openmode, mastername)
char	**mastername;		/* pass name of master device to here */
int     openmode;		/* the mode to open() the master with */
{
	int     	fdes;		/* file descriptor */
	DIR		*dir;		/* PTYDIR directory */
	struct	direct	*file;		/* entry from the directory */
	struct	stat	statbuf;
	char    	ptyfull[MAX_PTYNAME];	/* Full name */
	static	char	ptym[DIRSIZ+1];

	dir = opendir(PTYM_DIR);

	if (dir == NULL)
		return(-1);

	while ((file = readdir(dir)) != NULL)
	{
		if (file->d_namlen == 0)
			continue;
		strncpy(ptym, file->d_name, file->d_namlen);
		ptym[file->d_namlen] = '\0';

		strcpy(ptyfull, PTYM_DIR);
		strcat(ptyfull, ptym);

		if (stat(ptyfull, &statbuf) != 0
		 || (statbuf.st_mode & S_IFMT) != S_IFCHR
		 || (fdes = open(ptyfull, openmode)) < 0)
			continue;

		*mastername = ptym;
		return(fdes);
	}

	/* Ran out of directory entries, and could not find an unused pty */
	errno = 0;
	return(-1);
}
