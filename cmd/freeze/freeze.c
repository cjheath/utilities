/*
 *	Freeze: freeze directories so that they are unwritable to group.
 *
 *	Useful to prevent changes during makes.
 *
 *	This program must be setuid root.  It will only touch directories
 *	if the real user can read and write them, and the directory has
 *	group write enabled.
 */
#include	<unistd.h>
#include	<stdio.h>
#include	<sys/stat.h>

char*	myname;

main(argc, argv)
int	argc;
char**	argv;
{
	int	problems = 0;

	myname = *argv;
	if (geteuid())
	{
		fprintf(stderr, "%s: must be setuid root\n", myname);
		exit(1);
	}
	for (argc--, argv++; argc > 0; argc--, argv++)
		problems |= freeze(*argv);
	exit(problems);		/* NOTREACHED */
}

freeze(dir)
char*	dir;
{
	struct	stat	statb;

	if (access(dir, R_OK|W_OK) < 0	/* not writeable or non-existent */
	 || stat(dir, &statb) < 0)	/* not stat'able */
	{
	err:	perror(dir);
		return 1;
	}

	if ((statb.st_mode & S_IWGRP) == 0)
	{
		fprintf(stderr, "%s: must be group-writeable to freeze\n", dir);
		return 1;
	}

	/* S_IWOTH is included here for safety. It should not have been set. */
	if (chown(dir, getuid(), GID_NO_CHANGE) < 0
	 || chmod(dir, statb.st_mode & ~(S_IWGRP|S_IWOTH) | S_IWUSR) < 0)
		goto err;
	return 0;
}
