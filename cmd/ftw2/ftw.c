/*
 *	File Tree Walk.
 */
#include	<sys/types.h>
#include	<sys/stat.h>
#include	<sys/dir.h>
#include	<stdlib.h>

#define	FTW_F		0
#define	FTW_D		1
#define	FTW_DNR		2
#define	FTW_NS		3

static	char	name[1024];

ftw(from, func, nfd)
char	*from;
int	(*func)();
int	nfd;
{
	register	f, r;
	register char	*np;
	char		*dbuf;
	struct	stat	db, sb;
	struct	direct	*dp;

	if (stat(from, &db) < 0)
	{
		if (access(from, 0) < 0)
			return;

		/*
		 *	A file that exists but we can't stat it.
		 */
		(*func)(from, &db, FTW_NS);
		return;
	}

	if ((db.st_mode&S_IFMT) != S_IFDIR)
	{
		(*func)(from, &db, FTW_F);
		return;
	}

	/*
	 *	Ok, now get the directory.
	 *	Allow for a few more entries to be made between stat and read.
	 */
	if ((dbuf = malloc(db.st_size+1024)) == 0)
		return;
	if ((f = open(from, 0)) < 0)
	{
		(*func)(from, &db, FTW_DNR);
		free(dbuf);
		return;
	}
	r = read(f, dbuf, db.st_size+1024);
	close(f);
	if (r < 0)
	{
		(*func)(from, &db, FTW_DNR);
		goto out;
	}

	/*
	 *	Visit the directory.
	 */
	(*func)(from, &db, FTW_D);

	strcpy(name, from);
	np = name+strlen(from);
	while (np > name && np[-1] == '/')
		np--;
	*np++ = '/';

	for (
		dp = (struct direct *)dbuf;
		(char *)dp < dbuf+r;
		dp++
	)
	{
		if (dp->d_namlen <= 0)
			continue;

		/*
		 *	Skip . and ..
		 */
		if (dp->d_name[0] == '.')
			if (dp->d_namlen == 1
			 || dp->d_namlen == 2 && dp->d_name[1] == '.')
				continue;

		*np = '\0';	/* Better than strncpy, it null terminates */
		strncat(np, dp->d_name, dp->d_namlen);
		ftw(name, func, nfd-1);
	}

 out:
	free(dbuf);
	return;
}

#ifdef	TEST
fn(name, sp, flag)
char	*name;
struct	stat	*sp;
int	flag;
{
	printf(
		"%s%s\n",
		name,
		(flag == FTW_D || flag == FTW_DNR) ? "/" : ""
	);
	return 0;
}

main(argc, argv)
char	**argv;
{
	while (--argc > 0)
		ftw(*++argv, fn, 57);
}
#endif
