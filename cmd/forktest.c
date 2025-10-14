/*
 * Called from main, this function prints various environmental information.
 */
#include	<stdio.h>
#include	<stdlib.h>
#include	<sys/types.h>
#include	<fcntl.h>
#include	<sys/stat.h>

#if	!defined(S_ISLNK) && defined(S_IFMT) && defined(S_IFLNK)
#define	S_ISLNK(m)	(((m)&S_IFMT) == S_IFLNK)
#endif
#if	!defined(S_ISSOCK) && defined(S_IFMT) && defined(S_IFSOCK)
#define	S_ISSOCK(m)	(((m)&S_IFMT) == S_IFSOCK)
#endif

#if	defined(SYSV)
#define	environ	_environ;
#endif

extern char**	environ;

#ifdef	TEST
#define	forktest	main
#endif

int
forktest(int argc, char** argv)
{
	int		i;

	fprintf(stderr, "forktest:\nargc=%d\n", argc);
	for (i = 0; i < argc; i++)
		fprintf(stderr, "\targv[%d]=%s\n", i, argv[i]);

	fprintf(stderr, "first 60 fds\n");
	for (i = 0; i < 60; i++)
	{
		struct	stat	sb;
		int		fs;

		if (fstat(i, &sb) < 0)
			continue;
		fs = fcntl(i, F_GETFL, (void*)0);	/* File flags */

		fprintf(stderr, "\t%d: 0x%lX, %s%s%s%s%s%s%s",
			i,
			(long)sb.st_mode,
			S_ISLNK(sb.st_mode) ? "symlink" : "",
			S_ISREG(sb.st_mode) ? "regular file" : "",
			S_ISDIR(sb.st_mode) ? "directory" : "",
			S_ISCHR(sb.st_mode) ? "character device" : "",
			S_ISBLK(sb.st_mode) ? "block device" : "",
			S_ISFIFO(sb.st_mode)? "fifo" : "",
			S_ISSOCK(sb.st_mode)? "socket" : ""
		);
		fprintf(stderr, "%s%s%s",
			(fcntl(i, F_GETFD, (void*)0) & 01)
				? " close-on-exec"
				: "",
			(fs&O_NONBLOCK) ? " non-blocking" : "",
			(fs&O_APPEND) ? " append" : ""
		);
#if	defined(F_ASYNC)
		fprintf(stderr, "%s", (fs&O_ASYNC) ? " async" : "");
#endif
#if	defined(F_GETOWN)
		fprintf(stderr, " SIGIO to %d", fcntl(i, F_GETOWN, (void*)0));
#endif
		fprintf(stderr, "\n");
	}

	fprintf(stderr, "environ:\n");
	for (i = 0; environ[i]; i++)
		fprintf(stderr, "\t%s\n", environ[i]);

	return EXIT_SUCCESS;
}
