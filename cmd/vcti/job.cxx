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
#include	<osfcn.h>
#include	<stdlib.h>
#include	<sys/utsname.h>

#include	"holdsigs.hxx"

#include	"types.hxx"
#include	"assert.hxx"
#include	"vector.hxx"
#include	"rect.hxx"
#include	"lkey.hxx"
#define	Key	LKey
#include	"win.hxx"
#include	"screen.hxx"
#include	"mgdwin.hxx"
#include	"mscreen.hxx"
#include	"ctimgr.hxx"

#include	"getpty.hxx"
void		message(char*, ...);

extern	termio		tty;			/* Original tty settings */
extern	MScreen*	screenp;

#include	"job.hxx"

#define		BPI		32		/* Bits in an int */
#define		SYSTEM_CHAR	'\001'		/* To get system job */

/*
 *	Create a new job.
 */
Job::Job(char* acmd)
{
	char*		ptym;			// Pty master name
	char		slave[MAX_PTYNAME];	// Pty slave pathname
	int		sfd;			// Slave fd
	char*		binsh;			// Pathname of shell
	char*		sh;			// Basename of shell
	int		exec_errno = 0;		// vfork result communication
	char		buf1[20];		// LINES=NN for putenv
	char		buf2[20];		// COLUMNS=NN for putenv

	state = JOSFailed;			// Pessimistic

	static	boolean	init = FALSE;
	if (!init)
	{
		select_mask[0] |= 01;		// select stdin as well
		signal(SIGCLD, Job::Funeral);	// Prepare even now for death
		init = TRUE;
	}

	/*
	 *	Get a pty.
	 */
#ifdef	O_NDELAY
	if ((fd = getpty(O_RDWR|O_NDELAY, ptym)) <= 0)
#else
	if ((fd = getpty(O_RDWR, ptym)) <= 0)
#endif
	{
		message("No free pty's\r\n");
		return;
	}
	strcpy(pty, ptym);

	/* Get slave pty name */
	pty[0] = 't';
	strcpy(slave, PTYS_DIR);
	strcat(slave, pty);

	/* Check that slave can be opened */
	if ((sfd = open(slave, O_RDWR)) < 0)
	{
		message("Can't open slave pty: %!\r\n");
		return;
	}
	close(sfd);

	/*
	 *	Create a shell to run in the window.
	 */
	if ((binsh = getenv("SHELL")) == NULL)
		binsh = "/bin/sh";
	if ((sh = strrchr(binsh, '/')) == NULL)
		sh = binsh;
	else
		sh++;

	if (acmd && *acmd)
		strcpy(cmd, acmd);
	else
		strcpy(cmd, sh);

	/*
	 *	Create the window.
	 */
	static	int	height = screenp->lines/2 - 1;
	static	int	top = 10000;	// Place first window at top

	if (top+height*2 > screenp->lines)
		top = 1;		// Place window at top of screen
	else
		top = top+height+1; // Place window down by one window height

	w = new MgdWin(screenp, height, 80);
	w->ViewPort(top, 0, height, 80);
	w->Title((uchar*)cmd);
	w->SetClientData(this);
	w->Map();

	// Link it into job list.
	next = first;
	first = this;

	switch (pid = vfork())
	{
	case -1:		/* Fork failed */
		message("Fork failed: %!\r\n");
		pid = 0;
		return;

	default:		/* Parent */

		/* The next line depends on vfork behaviour */
		if (errno = exec_errno)
		{
			close(fd);
			message("Exec failed: %!\r\n");
			return;
		}
//		if (current != sysjob)
//			previous = current;
		current = this;
		select_mask[fd/BPI] |= (01 << (fd%BPI));
		state = JOSOpen;
		return;

	case 0:			/* Child */
		/* Close all files. */
		for (int i = 0; i < _NFILE; i++)
			close(i);

		/*
		 * Open the slave pty so it becomes our controlling terminal.
		 */
		setpgrp();
		open(slave, O_RDWR);
		dup(0);
		dup(0);

		ioctl(0, TCSETAW, &tty);

		/*
		 *	Should remove this stdio stuff!!!
		 */
		sprintf(buf1, "LINES=%d", w->lines);
		putenv(buf1);
		sprintf(buf2, "COLUMNS=%d", w->cols);
		putenv(buf2);

		putenv("TERM=osaterm");

		if (cmd && *cmd)
			execl("/bin/sh", "sh", "-c", cmd, 0);
		else
			execl(binsh, sh, 0);

		exec_errno = errno;

		/* Use this if vfork behaviour doesn't work.... */
		printf("Exec failed: %!\r\n");		/* goes to PTY */

		_exit(1);
	}
}

/*
 *	Job j died, clean it up.
 */
Job::~Job()
{
	register Job*	j;
	register Job*	pj;

	// Find previous Job and unlink this one.
	for (pj = 0, j = first; j && j != this; pj = j, j = j->next)
		;
	if (!j)
		return;		// Not on list???

	if (pj)
	{
		current = pj;
		pj->next = next;
	}
	else
		current = first = next;

	close(fd);		/* Free the pty */
	kill(-pid, SIGHUP);	/* Kill remaining processes if any */
	delete w;		/* Destroy the window */
	select_mask[fd/BPI] &= ~(01 << (fd%BPI));
}

/*
 *	Given a WiM keystroke, pass it to the job.
 */
void
Job::Input(Event* ep)
{
	char	ch;

	switch (ep->type)
	{
	case EvKey:
		switch (ep->key)
		{
		case KeyReturn:	ch = '\n'; break;
		case KeyBack:	ch = '\b'; break;
		case KeyTab:	ch = '\t'; break;
		case KeyForm:	ch = '\f'; break;	/* form feed (^L) key */
		case LKeyCancel: ch = '\005'; break;	// ^E
#if 0
		case SYSTEM_CHAR:	// BREAK ?
			return;
#endif

		default:
			if (!ep->key.IsOneByte())
				return;
			ch = (char)(int)ep->key;
		}
		write(fd, &ch, 1);	/* Pass to job */
		break;

	case EvFocusIn:			// window received focus
		current = (Job*)ep->client_data;
		break;

	case EvFocusOut:		// window lost focus
		if (current && (Job*)ep->client_data == current)
			current = 0;
		break;

	case EvConfigureNotify:		// notify changes e.g. posn and size
		if (w->vlines < w->lines)	// Smaller; ditch topmost lines
			w->Scroll(0, w->lines, w->lines-w->vlines);
		w->Size(w->vlines, w->vcols);
#define	CLAMP(v, min, max)	((v)>(max)?(max):((v)<(min)?(min):(v)))
		w->Move(
			CLAMP(w->cline, 0, w->lines-1),
			CLAMP(w->ccol, 0, w->cols-1)
		);
#undef	CLAMP
		break;

	case EvMap:			// window is "visible"
	case EvUnMap:			// window is not visible (iconified)
	case EvDestroyRequest:		// winmgr request window to be closed
	default:
		return;
	}

}

void
Job::Output()
{
	register int	r;
#ifdef	O_NDELAY
	char		buf[32];
	register char	*bp;
#else
	char		buf[1];
#endif

	errno = 0;
	if ((r = read(fd, buf, sizeof(buf))) < 0)
	{
		if (errno != EINTR)
			message("Pty read failed: %!\r\n");
	}
	else if (r)
	{
#ifdef	O_NDELAY
		for (bp = buf; bp < buf+r; )
			Output(*bp++);
#else
		Output(*buf);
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
void
Job::Output(char c)
{
	register int	line, col;

	if (state == JOSSeenr)
	{
		col = c - 0x40;
		if (col < 0)
			col = 0;
		if (col >= w->cols)
			col = w->cols-1;
		w->Move(w->cline, col);
		state = JOSOpen;
		return;
	}

	if (state == JOSLeadin)
	{
		line = w->cline;
		col = w->ccol;
		state = JOSOpen;

		switch (c)
		{
		case 0x01:		/* Up */
			if (line > 0)
				line--;
			else
				line = w->lines-1;
			break;

		case 0x02:		/* Down */
			if (line < w->lines-1)
				line++;
			else
				line = 0;
			break;

		case 0x03:		/* Right */
			if (col < w->cols-1)
				col++;
			else
				col = 0;
			break;

		case 0x04:		/* Left */
			if (col > 0)
				col--;
			else
				col = w->cols-1;
			break;

		case 0x05:		/* Clear to end of line */
			w->Clear(line, col, line+1, w->cols);
			break;

		case 0x06:		/* Clear to end of screen */
			if (col)
			{
				w->Clear(line, col, line+1, w->cols);
				w->Clear(line+1, 0, w->lines, w->cols);
			}
			else
				w->Clear(line, 0, w->lines, w->cols);
			break;

		case 0x07:		// Reverse Index
			w->Scroll(0, w->lines, -1);
			break;

		case 0x0C:		/* Insert line */
			w->Scroll(line, w->lines, -1);
			break;

		case 0x0D:		/* Delete line */
			w->Scroll(line, w->lines, 1);
			break;

		default:
			if (c >= 0x40)
			{		/* Row, column position */
				line = c-0x40;
				if (line < 0)
					line = 0;
				if (line >= w->lines)
					line = w->lines-1;
				state = JOSSeenr;
				break;
			}

			if (c >= 0x20)
				w->NewPen(c&0x1F);	/* Pen (attribute) */
			return;
		}
		w->Move(line, col);
		return;
	}

	switch (c)
	{
	case 0x10:
		state = JOSLeadin;
		break;

	case '\n':
		if (w->cline == w->lines-1)
		{
			int	ccol = w->ccol;

			w->Scroll(0, w->lines, 1);
			w->Move(w->lines-1, ccol);
		}
		else
			w->Move(w->cline+1, w->ccol);
		break;

	case '\b':
		if (w->ccol > 0)
			w->Move(w->cline, w->ccol-1);
		break;

	case '\t':
		col = (w->ccol+8)&~07;
		if (col > w->cols)
			col = 0;
		w->Move(w->cline, col);
		break;

	case '\f':
		w->Clear();
		w->Move(0, 0);
		break;

	case '\007':
		screenp->Bell();
		break;

	case '\r':
		w->Move(w->cline, 0);
		break;

	default:
		if (c <= 0)
			return;

		if (c < ' ')
		{
			Output('^');
			c += '@';
		}

		w->Add((uchar*)&c, 1);

		// Add line wrap
		if (w->ccol > w->cols)
		{
			w->Move(w->cline+1, 0);
			if (w->cline >= w->lines)
			{
				// Perform autoscroll at end of screen
				w->Scroll(0, w->lines, 1);
				w->Move(w->lines-1, 0);
			}
		}
		break;
	}
}

/*
 *	Run the jobs.
 */
void
Job::Run()
{
	register int	r;
	int		rd[2];
	register Job	*j;
	Event		ev;

	while (first)
	{
		// After FocusOut and before FocusIn, current is NULL
		if (!current)
		{
			sig_hold();		// Hold off signals
	 		screenp->GetEvent(&ev);	// Get input
			first->Input(&ev);	// and pass it to ANY job
			sig_unhold();		// Let those signals roll on!
			continue;
		}

		current->w->Front();
//!!			screenp->InsWant(current->insert_mode);
		screenp->Synchronise();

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

		sig_hold();	/* Hold off signals */

		// Is keyboard input ready?
		if (rd[0]&01)
		{
	 		screenp->GetEvent(&ev);	// Get input
			current->Input(&ev);	// and pass it to job
		}

		// Process current job's output first
		if (current && rd[current->fd/BPI] & (01 << (current->fd%BPI)))
		{
			current->Output();
			rd[current->fd/BPI] &= ~(01 << (current->fd%BPI));
		}

		// Process other job's output
		for (j = first; j; j = j->next)
		{
			if (j->state == JOSFailed)
				continue;

			// Can the job's pty receive output?
			if (rd[j->fd/BPI] & (01 << (j->fd%BPI)))
				j->Output();
		}

		sig_unhold();		/* Let those signals roll on! */
	}
}

/*
 *	We come here when a child dies.
 *	Work out which job it is and destroy it.
 */
void
Job::Funeral(int)
{
	register Job	*j;
	int		status;
	pid_t		deadpid;

	while ((deadpid = wait(&status)) < 0 && errno == EINTR)
		;
	for (j = first; j; j = j->next)
	{
		if (j->pid == deadpid)
		{
			delete j;
			break;
		}
	}

	if (deadpid > 0 && !j)
		message("Strangeness: pid %d died?!\r\n", deadpid);

	signal(SIGCLD, Funeral);
}

static void
catchalarm(int)
{
	signal(SIGALRM, catchalarm);
}

/*
 *	Send all jobs a HUP signal.
 */
void
Job::Genocide()
{
	register pid_t	deadpid;
	int		status;
	register Job*	j;

	signal(SIGCLD, SIG_DFL);
	for (j = first; j; j = j->next)
	{
		if (j->pid > 0
		 && kill(-j->pid, SIGHUP) < 0
		 && errno != ESRCH)
			message("kill failed pgrp %d: %!\r\n", j->pid);
	}

	/*
	 *	Wait for the processes to die.
	 */
	signal(SIGALRM, catchalarm);
	alarm(3);
	while (deadpid = wait((int *)0))
	{
		if (deadpid < 0)
			break;

		/* Find the job that died */
		for (j = first; j; j = j->next)
		{
			if (j->pid != deadpid)
				continue;
			message("Job %d killed\r\n", j->pid);
			delete j;
			break;
		}
	}
	alarm(0);
	signal(SIGALRM, SIG_DFL);

	/*
	 *	Violently kill any processes that didn't die.
	 */
	status = 0;
	for (j = first; j; j = j->next)
	{
		if (j->pid == 0)
			continue;
		if (kill(-j->pid, SIGKILL) < 0)
			message("kill -9 failed pgrp %!\r\n", j->pid);
		else
		{
			message("Murdering job %d\r\n", j->pid);
			status = 1;
		}
	}
	if (status)
		sleep(1);

	signal(SIGCLD, Funeral);
}
