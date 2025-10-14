/*
 *	Run a command under a pty to allow piping stdin and stdout.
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

extern	char	*sys_errlist[];
extern	int	errno, sys_nerr;
typedef	int	bool;
#define	FALSE	0
#define	TRUE	1

#define		PTYM_DIR	"/dev/ptym/"	/* directory of master ptys */
#define 	PTYS_DIR	"/dev/pty/"	/* directory of slave ptys */
#define		MAX_PTYNAME	100		/* max size of pty names */

char		*myname;
int		inputpid;
int		childpid;
int		childstatus;
bool		done = FALSE;
int		deadpid = 0;
int		deadstatus;
void		exit(), _exit();

/*
 *	Donothing to trick the global optimizer
 */
/*ARGSUSED*/
void
zip(pi)
int	*pi;
{
}

funeral()
{
	deadpid = wait(&deadstatus);
	if (deadpid == childpid)
	{
		childstatus = deadstatus;
		done = TRUE;
	}
	signal(SIGCLD, funeral);
}

main(argc, argv)
int	argc;
char	**argv;
{
	int		i, r;
	int		mfd, sfd;		/* pty file descriptors */
	char		*ptym;			/* ptr to pty master name */
	char		slave[MAX_PTYNAME];	/* Slave pty name */
	char		master[MAX_PTYNAME];	/* Master pty name */
	int		failed = 0;		/* Mustn't be a register */
	int		st;			/* Wait() status */
	struct	termio	tty;
	char		buf[256];		/* I/O buffer */

	zip(&failed);				/* Prevent register usage */

	if (myname = strrchr(argv[0], '/'))
		myname++;
	else
		myname = argv[0];

	if (argc <= 1)
	{
		fprintf(
			stderr,
			"Usage: %s command [ args ... ]\n",
			myname
		);
		exit(1);
	}

	ioctl(2, TCGETA, &tty);
	tty.c_lflag &= ~ECHO;

	/*
	 *	Get a master pty open for writing.
	 */
	if ((mfd = getpty(O_RDWR, &ptym)) <= 0)
	{
		fprintf(stderr, "%s: no free ptys\n", myname);
		exit(1);
	}

	/* Get slave pty name */
	strcpy(slave, PTYS_DIR);
	strcat(slave, "t");
	strcat(slave, ptym+1);

	/* Check that slave can be opened */
	if ((sfd = open(slave, O_RDWR)) < 0)
	{
		fprintf(
			stderr,
			"%s: slave pty: %s\n",
			myname,
			sys_errlist[errno]
		);
		return;
	}
	close(sfd);

	signal(SIGCLD, funeral);		/* Catch child deaths */

	/*
	 *	Fork a process to run the command
	 */
	switch (childpid = vfork())
	{
	case -1:		/* Fork failed */
		fprintf(
			stderr,
			"%s: failed to fork command: %s\n",
			myname,
			sys_errlist[errno]
		);
		exit(1);

	case 0:			/* Child */

		for (i = 0; i < _NFILE; i++)
			close(i);	/* Close all files. */

		/*
		 * Open the slave pty so it becomes our controlling terminal.
		 */
		setpgrp();
		open(slave, O_RDWR);	/* Opens onto fd 0 */
		dup(0);			/* Shut lint up */
		dup(0);

		ioctl(0, TCSETAW, &tty);

		execvp(argv[1], argv+1);

		failed = errno;		/* Use vfork semantics if possible */
		_exit(1);

	default:		/* Parent */
		break;
	}

	/* The next two lines depend on vfork behaviour */
	if (failed)
	{
		fprintf(
			stderr,
			"%s: exec failed: %s\n",
			argv[1],
			sys_errlist[failed]
		);
		exit(1);
	}

	/*
	 *	Fork a process to copy our stdin onto the pty
	 */
	switch (inputpid = fork())
	{
	case -1:		/* Fork failed */
		fprintf(
			stderr,
			"%s: failed to fork input process: %s\n",
			myname,
			sys_errlist[errno]
		);
		exit(1);

	case 0:			/* Child */
		while ((r = read(0, buf, (unsigned)1)) > 0)
		{
			if ((st = write(mfd, buf, (unsigned)r)) != r)
				break;
			sleep(1);
		}

		/*
		 *	Signal EOF to the child in case the input didn't
		 *	cause the child to exit.  A zero-sized write
		 *	in REMOTE mode causes a zero-sized read on the slave.
		 *
		 *	WARNING: Lark's vomit.
		 *	Sending an EOF to the slave apppears to *hang up* the
		 *	pty completely and flush I/O queues BOTH WAYS.
		 *	Thus if some of the input has not been read or if
		 *	there is any more output due to follow, it will be
		 *	tossed.  So we wait 60 seconds for the input to
		 *	be read and processed before hanging up.
		 *
		 *	Of course, the input provided should be finished with
		 *	something that will cause the child to exit, so
		 *	normally we will be killed here rather than waiting
		 *	long enough to send EOF.
		 */

		sleep(60);

		ioctl(mfd, TIOCREMOTE, 1);	/* Enter remote mode */
		write(mfd, "", 0);		/* Send EOF */
		_exit(0);

	default:		/* Parent */
		break;
	}

	/*
	 *	Copy the command's output onto our output.
	 *	If a SIGCLD arrives, it may be the reader process not the cmd
	 *	so we don't want to be too hasty about finishing up.
	 */
	while (!done && (r = read(mfd, buf, 256)) != 0)
	{
		if (done)
			break;
		if (r < 0)
			continue;
		(void) write(1, buf, (unsigned)r);
	}

	kill(inputpid, 9);			/* Kill input if still there */

	exit(status(argv[1], childstatus));	/* Report exit status */
	/*NOTREACHED*/
}

/*
 *	Report on exit status of the command.
 */
status(cmd, st)
char	*cmd;
int	st;
{
	if ((st&0x7F) == 0x7F)
	{
		fprintf(stderr, "%s: killed by signal %d", cmd, (st>>8)&0xFF);
		if (st&0x80)
			fprintf(stderr, ", core dumped\n");
		else
			fprintf(stderr, "\n");
		return 1;
	}
	else if (st)
	{
		fprintf(stderr, "%s: exit(%d)\n", cmd, (st>>8)&0xFF);
		return (st>>8)&0xFF;
	}
	return 0;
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
		closedir(dir);
		return(fdes);
	}

	/* Ran out of directory entries, and could not find an unused pty */
	closedir(dir);
	errno = 0;
	return -1;
}
