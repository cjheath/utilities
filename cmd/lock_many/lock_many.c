/*
 *	lock_many.c
 *
 *	A program to do multiuser testing on the lockf() call.
 *
 *	Usage:	lock_many [ nusers [ nseconds ] ]
 *	Default: 12 processes for ten minutes.
 *
 *	Author: Clifford Heath, Australian Software Operation.
 *
 *	Description:
 *
 *	lock_many creates up to 15 processes that all hammer on a 64
 *	byte region of a temporary file created for the purpose.  The
 *	processes use all lock sizes from 1 to 63, at all file offsets
 *	from 0 to 63, all locks being contained entirely within the 64
 *	byte region.  Whether to lock or unlock, lock size and offset
 *	are randomly chosen.  The lock sizes are heavily biased in
 *	favour of very small lock sizes (a third of all locks are < 3
 *	bytes big), but all sizes from 1-63 are used.
 *
 *	All the child processes have an attachment to a pipe and to a
 *	semaphore.  The parent process reads packets (written to the
 *	pipe by its children) that describe the lock and unlock requests
 *	performed and the results, and checks them for correctness
 *	reporting any errors.  The children use the semaphore to ensure
 *	that the packets are written in the same order that the requests
 *	occur.  The children also use select() to generate short
 *	timeouts after each request, so as to encourage context
 *	switching among the children that the test requires.
 *
 *	The parent process uses an alarm timeout to decide when to stop
 *	reading the pipe.  This sets the length of time that the test
 *	runs for, defaulting to ten minutes.  When the timeout occurs,
 *	the parent closes the pipe, thereby killing the children with
 *	SIGPIPE on their next pipe write.  While the children are dying,
 *	the parent sleeps for a couple of seconds before deleting the
 *	semaphore (to avoid the children reporting semaphore EIDRM
 *	errors).
 */
#include	<sys/types.h>
#include	<sys/signal.h>
#include	<stdio.h>
#include	<unistd.h>
#include	<errno.h>

/*
 *	Default configuration.
 */
int	nusers	=	12;
int	time	=	10*60;	/* Ten minutes default */
#define	RANGE		64	/* Lock offset range */
#ifndef	MINLOCKSIZE
#define	MINLOCKSIZE	1	/* Minimum lock size */
#endif

int		num = 0;	/* Process number */
int		p[2];		/* Communication pipe */
struct	info
{
	int	pr;		/* Proc number */
	int	type;		/* Lock operation, L or U */
	int 	f, l;		/* First and last address locked */
	int	en;		/* errno */
};
struct info reader_info, writer_info;

/*
 *	Info about each operation performed.
 */
int		type;		/* Lock or unlock? */
long		first;		/* First location locked */
long		last;		/* Last location locked */
long		size;		/* Size of region locked = last-first+1 */

/*
 *	Critical section stuff
 */
#include	"sema.h"	/* Semaphore macros */
struct	sembuf	sem;		/* Semop arguments */
int		semid;		/* id of the semaphore */
#define SEMKEY	(key_t)0xfeedface

extern	int	errno;
void		_exit();

main(argc, argv)
char	**argv;
{
	register char	*tmp;
	char		*mktemp();
	register	fd, i;
	double		rsv;

	/*
	 *	Get arguments.
	 */
	if (argc > 1)
		nusers = atoi(argv[1]);
	if (argc > 2)
		time = atoi(argv[2]);

	if (sem_create(semid, &sem, SEMKEY, 0600) == -1)
	{
		fprintf(stderr, "Error %d creating semaphore\n", errno);
		exit(1);
	}

	if (pipe(p) < 0)
	{
		fprintf(stderr, "Can't pipe\n");
		exit(1);
	}

	/*
	 *	Make the reader process.
	 *	This is the parent, i.e. this routine returns IN THE CHILD.
	 */
	reader();

	/*
	 *	Make a temporary file.
	 */
#ifdef	ENFORCE
	if ((fd = creat(tmp = mktemp("/tmp/lkmXXXXXX"), 02666)) < 0)
#else
	if ((fd = creat(tmp = mktemp("/tmp/lkmXXXXXX"), 0666)) < 0)
#endif
	{
		fprintf(stderr, "Can't make temp file\n");
		exit(1);
	}
	unlink(tmp);

	/*
	 *	Spawn nusers-1 processes
	 */
	for (i = 1; i < nusers; i++)
	{
		switch (fork())
		{
		case -1:		/* Failed */
			fprintf(stderr, "Fork failed\n");
			exit(1);

		case 0:			/* Child */
			num = i;
			break;

		default:		/* Parent */
			continue;
		}
		break;		/* From loop */
	}

	signal(SIGPIPE, _exit); /* Exit without coredump when we time out */

	/*
	 *	Seed the random number generator and randomize.
	 */
	srand((unsigned)getpid());
	for (i = 0; i < 50; i++)
		rand();

	for (;;)
	{
		/* A real number, 0-1 */
		rsv = (double)(rand() % 8009)/8009;	/* A nice prime */
		rsv *= rsv*rsv;				/* Bias the values */
		size = rsv*RANGE;

		first = rand() % (RANGE-size);
		if (size < MINLOCKSIZE || first+size > RANGE)
			continue;
		last = first+size-1;

		type = (rand() & 0x4000) ? F_TLOCK : F_ULOCK;

		/*
		 * Raise before the seek, since the file descriptor is shared.
		 */
		if (sem_raise(semid, &sem) == -1)
		{
			if (errno != EIDRM)
				fprintf(
					stderr,
					"Error %d raising semaphore\n",
					errno
				);
			exit(1);
		}

		lseek(fd, first, 0);

		writer_info.pr = num;		/* Proc number */
		writer_info.type = type;	/* Lock operation, L or U */
		writer_info.f = first;		/* first address locked */
		writer_info.l = last;		/* last address locked */

		if (lockf(fd, type, size) < 0)
			writer_info.en = errno;	/* errno */
		else
			writer_info.en = 0;	/* errno */

		if (write(p[1], &writer_info, sizeof(writer_info)) != sizeof(writer_info))
		{
                        fprintf(stderr,"Pipe write failed, errno %d\n",errno);
			exit (2);
		}

		if (sem_lower(semid, &sem) == -1)
		{
			fprintf(stderr, "Error %d lowering semaphore\n", errno);
			exit(1);
		}

		kip(1);		/* Give up the CPU */
	}
}

/*
 *	The parent process becomes the results capture process,
 *	the child returns to spawn other processes and then joins them
 *	in locking regions of the file.
 */
int		locked[RANGE];	/* pid of process that has this byte locked */
int		timesup = 0;

timeout() { timesup++; }

reader()
{
	register	i;
	register	n;		/* Number of values from scanf */
	register	errors = 0;
	register	locktries = 0;
	register	lockfails = 0;
	int		pid;
	int		fail, failed;
	char		*gets();

	switch (pid = fork())
	{
	case -1:			/* Failed */
		fprintf(stderr, "Can't fork reader\n");
		exit(1);

	case 0:				/* Child */
		/*
		fprintf(stderr, "reader is pid %d\n", pid);
		 */
		close(p[0]);
		return;

	default:			/* Parent */
		close(p[1]);
		break;
	}

	signal(SIGALRM, timeout);
	alarm(time);

	/*
	 *	Parent process;
	 *	read output from lockers, checking the operations.
	 */
	while (!timesup)
	{
		int		pr;	/* Proc number */
		int		ltype;	/* Lock operation, L or U */
		int		f, l;	/* First and last address locked */
		int		en;	/* errno */

		read(p[0], &reader_info, sizeof(reader_info));

		if (timesup)
			break;	/* timed out inside read() */

		pr = reader_info.pr;		/* Proc number */
		ltype = reader_info.type;	/* Lock operation, L or U */
		f = reader_info.f;		/* first address locked */
		l = reader_info.l;		/* last address locked */
		en = reader_info.en;		/* errno */

		pr++;

		failed = en != 0;

		switch (ltype)
		{
		case F_ULOCK:			/* Unlock the region */
			for (i = f; i <= l; i++)
				if (locked[i] == pr)
					locked[i] = 0;
			if (failed)
			{
				errors++;
				printf(
					"%X unlock from %d to %d errno %d\n",
					pr, f, l, en
				);
			}
			break;

		case F_TLOCK:			/* Lock the region */
			fail = 0;
			locktries++;
			for (i = f; i <= l; i++)
				if (locked[i] && locked[i] != pr)
					fail = 1;	/* should fail */
			if (fail)
				lockfails++;
			if (fail && !failed)
			{
				errors++;
				log_err(pr, f, l, en);
			}
			else if (!fail && failed)
			{
				errors++;
				log_err(pr, f, l, en);
			}

			if (!failed)
				for (i = f; i <= l; i++)
					locked[i] = pr;
			break;

		default:
			fprintf(stderr, "Reader: funny record type!\n");
			break;
		}

	}

	printf("%d failures in %d lock attempts, %d collisions\n", errors, locktries, lockfails);

	close(0);
	sleep(2);

	sem_delete(semid);

	exit(errors != 0);
}


log_err(pr, f, l, en)
int	pr, f, l, en;
{
	register i;

	printf("%1X: ", pr);
	if (en)
		printf("errno %d; ", en);

	for (i = 0; i < RANGE; i++)
	{
		if (i == f)
			printf("\33&dJ");
		printf("%1X", locked[i]);
		if (i == l)
			printf("\33&d@");
	}
	printf("\n");
}


#include	<time.h>

/*
 *	Sleep for n milliseconds.
 */
kip(n)
int	n;
{
	struct	timeval	t;

	t.tv_usec = n%1000*1000;
	t.tv_sec = n/1000;
	select(0, (int *)0, (int *)0, (int *)0, &t);
}
