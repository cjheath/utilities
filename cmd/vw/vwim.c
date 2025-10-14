/*
 *	Terminal windows.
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
#include	"wim.h"

#define		MAXJOB		10
#define		PTYM_DIR	"/dev/ptym/"	/* directory of master ptys */
#define 	PTYS_DIR	"/dev/pty/"	/* directory of slave ptys */
#define		MAX_PTYNAME	100		/* max size of pty names */
#define		BPI		32		/* Bits in an int */
#define		LINESIZE	256		/* Line buffer size */
#define		SYSTEM_CHAR	'\001'		/* To get system job */

#define	OPEN	0	/* Open state */
#define	LEADIN	1	/* Seen the ^P */
#define	SEENR	2	/* Seen the row coord of a cursor position sequence */

typedef struct
{
	int	fd;
	int	pid;
	int	status;
	int	state;			/* Emulator state */
	char	pty[DIRSIZ];		/* Pty name */
	char	cmd[LINESIZE];		/* Command */
	Win	*w;
}
	Job;

Job		job[MAXJOB], *cj, *pj;
int		njob = 1;
struct	termio	tty, raw, cooked;
int		select_mask[2];
int		catchbreak();
int		funeral();
void		make_job();
char		*getenv();

main(argc, argv)
int	argc;
char	**argv;
{
	register	c;
	register Job	*j;
	char		ch;
	char		cmd[LINESIZE];
	char		*cp, *ec;

	ioctl(0, TCGETA, &tty);
	WimInit((char *)0, 0, 1);
	WimSetCap(WC_PASSCTLCHARS, 1);
	WimClear(WimBase);
	WimSkipEnd();

	make_system_job();

	signal(SIGCLD, funeral);

	run();			/* NOTREACHED */
}

ctrace()
{
}

#define	SYS_NMENU	4
int	sys_mpos = -1;
int	sys_mcols[SYS_NMENU];
char	*sys_menu[] =
{
	"Create",
	"Exit",
	"Kill",
	"Next",
	(char *)0
};

make_system_job()
{
	register int	i, col;
	char		**smp;

	pj = cj = job;
	cj->pid = -1;
	cj->w = WimCreate(1, COLS, (Char *)0);
	WimChPen(cj->w, P_INVERSE|P_HALF, COLS);
	WimViewPort(cj->w, LINES-1, 0, 1, COLS, L_NONE, P_NORMAL);
	select_mask[0] = 01;		/* Always read the keyboard */

	/*
	 *	Paint the system menu window
	 */
	WimPen(cj->w, P_NORMAL);
	for (i = col = 0, smp = sys_menu; *smp; smp++, i++)
	{
		sys_mcols[i] = col;
		WimMove(cj->w, 0, col);
		WimSAdd(cj->w, *smp);
		col += strlen(*smp)+1;
	}
	sys_moveto(0);		/* Create */
}

/*
 *	Window manager command processor.
 */
system_cmd(c)
char	c;
{
	register Win	*w = job->w;

	WimFront(w);
 again:
	switch (c)
	{
	case SYSTEM_CHAR:	/* Return to previous job */
		cj = pj;
		pj = job;
		break;

	case K_RETURN:
		c = sys_menu[sys_mpos][0] - 'A'+'a';
		goto again;

	case K_LEFT:
		sys_moveto((sys_mpos+SYS_NMENU-1)%SYS_NMENU);
		break;

	case K_RIGHT:
		sys_moveto((sys_mpos+1)%SYS_NMENU);
		break;

	case 'k':
	case 'K':
		kill(-pj->pid, SIGHUP);	/* Kill processes if any */
		sys_moveto(3);
		break;

	case 'N':
	case 'n':
		sys_moveto(3);
		next_job(pj);
		break;

	default:
		WimBell();
		break;

	case 'X':
	case 'x':
	case 'e':
	case 'E':
		sys_moveto(1);
		message("Really exit ?");
		c = WimKey();
		if (c == 'y' || c == 'Y')
			kill_all();
		WimEnd(WimBase);
		exit(0);

	case 'C':
	case 'c':
		sys_moveto(0);
		WimFlush();
		make_job("");
		break;
	}
}

sys_moveto(pos)
int	pos;
{
	if (pos == sys_mpos)
		return;

	if (sys_mpos >= 0)
	{
		WimMove(job->w, 0, sys_mcols[sys_mpos]);
		WimChPen(job->w, P_INVERSE|P_HALF, strlen(sys_menu[sys_mpos]));
	}
	sys_mpos = pos;
	WimMove(job->w, 0, sys_mcols[sys_mpos]);
	WimChPen(job->w, P_NORMAL, strlen(sys_menu[sys_mpos]));

	/*
	 *	Cause a redraw to fix highlighting problems.
	 */
	WimHide(job->w);
	WimFront(job->w);
}

catchalarm()
{
	signal(SIGALRM, catchalarm);
}

/*
 *	We come here when a child dies.
 *	Work out which job it is, and call cremate().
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
			cremate(j);
			break;
		}
	}

	if (pid > 0 && j >= job+MAXJOB)
		message("Strangeness: pid %d died?!\r\n", pid);

	if (cj == j)
		next_job(cj);

	signal(SIGCLD, funeral);
}

/*
 *	Job j died, clean it up.
 */
cremate(j)
register Job	*j;
{
	close(j->fd);			/* Free the pty */
	kill(-j->pid, SIGHUP);		/* Kill remaining processes if any */
	WimDestroy(j->w);		/* Destroy the window */
	select_mask[j->fd/BPI] &= ~(01 << (j->fd%BPI));
	j->fd = j->pid = 0;		/* Flag job structure as free */
}

/*
 *	Set current job to next, if any.
 *	Don't select the system job unless there aren't any others.
 */
next_job(sj)
register Job	*sj;
{
	register Job	*j;

	for (
		j = sj+1;	/* Begin with the job after the current one */
		j != sj;	/* Go until you find it again */
		j = ((j >= job+njob) ? job+1 : j+1)
	)
	{
		if (j >= job+njob)	/* happens if sj == job+njob-1 */
			continue;
		if (j->pid > 0)
			break;
	}
	if (j->pid == 0)
		j = job;	/* None left, use system job */

	if (cj != job)
		pj = cj;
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
	Win		*newwin();
	char		buf1[20];
	char		buf2[20];

	/* Find a free slot */
	for (j = job; j < job+MAXJOB; j++)
		if (j->pid == 0)
			break;
	if (j > job+MAXJOB)
	{
		message("Too many windows, limit is %d\r\n", MAXJOB);
		return;
	}

	if (j-job >= njob)
		njob = j-job+1;

	j->state = OPEN;

	/*
	 *	Get a pty.
	 */
#ifdef	O_NDELAY
	if ((j->fd = getpty(O_RDWR|O_NDELAY, &ptym)) <= 0)
#else
	if ((j->fd = getpty(O_RDWR, &ptym)) <= 0)
#endif
	{
		message("No free pty's\r\n");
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
		message("Can't open slave pty: %!\r\n");
		return;
	}
	close(fd);
	select_mask[j->fd/BPI] |= (01 << (j->fd%BPI));

	/*
	 *	Create the window.
	 */
	j->w = newwin();

	/*
	 *	Create a shell to run in the window.
	 */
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
		message("Fork failed: %!\r\n");
		j->pid = 0;
		return;

	default:		/* Parent */

		/* The next line depends on vfork behaviour */
		if (errno = failed)
		{
			close(j->fd);
			WimDestroy(j->w);
			j->pid = j->fd = 0;
			message("Exec failed: %!\r\n");
		}
		else
		{
			if (cj != job)
				pj = cj;
			cj = j;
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

	/*
	 *	Should remove this stdio stuff!!!
	 */
	sprintf(buf1, "LINES=%d", j->w->lines);
	putenv(buf1);
	sprintf(buf2, "COLS=%d", j->w->cols);
	putenv(buf2);
	putenv("TERM=vwim");

	if (cmd && *cmd)
		execl("/bin/sh", "sh", "-c", cmd);
	else
		execl(binsh, sh, 0);

	failed = errno;

	/* Use this if vfork behaviour doesn't work.... */
	printf("Exec failed: %!\r\n");		/* goes to PTY */

	_exit(1);
}

/*
 *	Get the user to size the window and then create it.
 */
Win *
newwin()
{
	register Win	*w;
	static	top;

	putenv("LINES=10");
	w = WimCreate(10, COLS, (Char *)0);
	WimViewPort(w, top, 0, 10, COLS, L_NONE, P_NORMAL);
	if (top)
		top = 0;
	else
		top = 11;
	return w;
}

/*
 *	Run the jobs.
 */
run()
{
	register int	r;
	int		rd[2];
	register Job	*j;

	for (;;)
	{
		WimFront(cj->w);
		WimSynchronise();

		if (njob == 1)
			goto startup;

		rd[0] = select_mask[0];
		rd[1] = select_mask[1];
		r = select(
			2*BPI,
			rd,
			(int *)0,
			(int *)0,
			(struct timeval *)0
		);

		if (r < 0 && errno == EINTR)
			continue;

		if (r < 0)
		{
			message("Select failed: %!\r\n");
			break;
		}

		holdsigs();	/* Hold off signals */

		for (j = job+1; j < job+njob; j++)
		{
			if (j->pid <= 0)
				continue;

			/*
			 *	Is job ready for output?
			 */
			if (rd[j->fd/BPI] & (01 << (j->fd%BPI)))
				do_output(j);
		}

		/*
		 *	Is keyboard input ready?
		 */
		if (rd[0]&01)
		{
			int	c;

		startup:
			c = WimKey();
			key_to_job(cj, c);
		}

		unholdsigs();	/* Let those signals roll on! */
	}
}

/*
 *	Given a WiM keystroke, pass it to the job.
 */
key_to_job(j, c)
register Job	*j;
register int	c;
{
	char	ch;

	if (cj == job)			/* For system job */
	{
		system_cmd(c);
		return;
	}
	else if (c == SYSTEM_CHAR)
	{
		pj = cj;
		cj = job;
		return;
	}

	switch (c)
	{
	case K_RETURN:	c = '\n'; break;
	case K_BACKS:	c = '\b'; break;
	case K_TAB:	c = '\t'; break;
	case K_FORM:	c = '\f'; break;	/* form feed (^L) key */

	case K_UP:
	case K_DOWN:
	case K_RIGHT:
	case K_LEFT:
	case K_HOMED:
	case K_CLRDISP:
	case K_CLRLINE:
	case K_INSLINE:
	case K_DELLINE:
	case K_DELCHAR:
	case K_INSCHAR:
	case K_ROLLUP:
	case K_ROLLDN:
	case K_NEXT:
	case K_PREV:
	case K_HOME:
	case K_BACKTAB:
	case K_SOFT0:
	case K_SOFT1:
	case K_SOFT2:
	case K_SOFT3:
	case K_SOFT4:
	case K_SOFT5:
	case K_SOFT6:
	case K_SOFT7:
	case K_POINT:	/* Pointing device, e.g. touch screen */
	case K_SELECT:
	case K_EOF:	/* End of file */
	case K_PRINT:	/* ^P used to print screens */
	case K_KEYS:	/* ^K; toggle functionkey display */
	case K_HELP:
	case K_DO:
	case K_REPLACE:
	case K_TIMER:	/* Time out expired */
		return;
	}

	ch = (char)c;
	write(cj->fd, &ch, 1);	/* Pass to job */
}

#ifdef	OLD_STUFF
/*
 *	If the job has died, report exit status.
 *	Else report it stopped.
 */
status(j)
Job	*j;
{
	printf("[%d]\t", j-job);
	if (j->pid == 0)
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
#endif

/*
 *	Sigpause code. Hold off some signals until our terminal writes finish.
 */
static long		oldmask;
static int		holding = 0;
long			sigblock(), sigsetmask();
#ifndef	sigmask
#define	sigmask(signo)	(1L<<(signo-1))
#endif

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

do_output(j)
register Job	*j;
{
	register int	r;
#ifdef	O_NDELAY
	char		buf[256];
	register char	*bp;
#else
	char		buf[1];
#endif

	errno = 0;
	if ((r = read(j->fd, buf, sizeof(buf))) < 0)
	{
		if (errno != EINTR)
			message("Pty read failed: %!\r\n");
	}
	else if (r)
	{
#ifdef	O_NDELAY
		for (bp = buf; bp < buf+r; )
			output(j, *bp++);
#else
		output(j, *buf);
#endif
	}
}

/*
 *	Terminal emulator. Write a byte to a window.
 *
 *	^L	clear screen
 *	^J	new line
 *	^M	carriage return
 *	^G	bell
 *	^H	backspace
 *	^I	tab
 *	^P^A	up
 *	^P^B	down
 *	^P^C	right
 *	^P^D	left
 *	^Prc	Cursor position. r, c are in range 0x40-0xFF (range of 192).
 *	^P^L	Insert line
 *	^P^M	Delete line
 *	^Pa	Attribute; a in 40-0x5F. low 5 bits are P_ equivalents.
 *	????	Label functionkey???
 */
output(j, c)
register Job	*j;
char		c;
{
	register int	line, col;

	if (j->state == SEENR)
	{
		col = c - 0x40;
		if (col < 0)
			col = 0;
		if (col >= j->w->cols)
			col = j->w->cols-1;
		WimMove(j->w, j->w->cline, col);
		j->state = OPEN;
		return;
	}

	if (j->state == LEADIN)
	{
		line = j->w->cline;
		col = j->w->ccol;
		j->state = OPEN;

		switch (c)
		{
		case 0x01:		/* Up */
			if (j->w->cline > 0)
				line--;
			else
				line = j->w->lines-1;
			break;

		case 0x02:		/* Down */
			if (j->w->cline < j->w->lines-1)
				line++;
			else
				line = 0;
			break;

		case 0x03:		/* Right */
			if (col < j->w->cols-1)
				col++;
			else
				col = 0;
			break;

		case 0x04:		/* Left */
			if (col > 0)
				col--;
			else
				col = j->w->cols-1;
			break;

		case 0x0C:		/* Insert line */
			WimScroll(j->w, line, j->w->lines-1, -1);
			break;

		case 0x0D:		/* Delete line */
			WimScroll(j->w, line, j->w->lines-1, 1);
			break;

		default:
			if (c >= 0x40)
			{		/* Row, column position */
				line = c-0x40;
				if (line < 0)
					line = 0;
				if (line >= j->w->lines)
					line = j->w->lines-1;
				j->state = SEENR;
				break;
			}

			if (c >= 0x20)
				WimPen(j->w, c&0x1F);	/* Pen (attribute) */
			return;
		}
		WimMove(j->w, line, col);
		return;
	}

	switch (c)
	{
	case 0x10:
		j->state = LEADIN;
		break;

	case '\n':
		if (j->w->cline == j->w->lines-1)
		{
			int	ccol = j->w->ccol;

			WimScroll(j->w, 0, j->w->lines-1, 1);
			WimMove(j->w, j->w->lines-1, ccol);
		}
		else
			WimMove(j->w, j->w->cline+1, j->w->ccol);
		break;

	case '\b':
		if (j->w->ccol > 0)
			WimMove(j->w, j->w->cline, j->w->ccol-1);
		break;

	case '\t':
		col = (j->w->ccol+8)&~07;
		if (col > j->w->cols)
			col = 0;
		WimMove(j->w, j->w->cline, col);
		break;

	case '\f':
		WimClear(j->w);
		break;

	case '\007':
		WimBell();
		break;

	case '\r':
		WimMove(j->w, j->w->cline, 0);
		break;

	default:
		if (c <= 0)
			return;

		if (c < ' ')
		{
			output(j, '^');
			c += '@';
		}

		WimAdd(j->w, &c, 1);

		/*
		 *	Turn screen wrap into scroll
		 */
		if (j->w->cline == 0 && j->w->ccol == 0)
		{
			WimScroll(j->w, 0, j->w->lines-1, 1);
			WimMove(j->w, j->w->lines-1, 0);
		}
		break;
	}
}

/*
 *	Send all jobs a HUP signal.
 */
kill_all()
{
	register int	pid;
	int		status;

	signal(SIGCLD, SIG_DFL);
	for (cj = job; cj < job+MAXJOB; cj++)
	{
		if (cj->pid > 0
		 && kill(-cj->pid, SIGHUP) < 0
		 && errno != ESRCH)
			message("kill failed pgrp %d: %!\r\n", cj->pid);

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
			message("Job %d killed\r\n", cj-job);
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
		if (cj->pid == 0)
			continue;
		if (kill(-cj->pid, SIGKILL) < 0)
			message("kill -9 failed pgrp %!\r\n", cj->pid);
		else
		{
			message("Murdering job %d\r\n", cj-job);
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

message(a, b, c, d, e, f)
int	a, b, c, d, e, f;
{
	char	buf[80];

	sprintf(buf, a, b, c, d, e, f);
	WimMove(job->w, 0, 0);
	WimLClear(job->w, 0);
	WimSAdd(job->w, buf);
}
