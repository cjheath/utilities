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
#include	<ndir.h>
#include	<fcntl.h>
#include	<sys/types.h>
#include	<sys/stat.h>
#include	<errno.h>
#include	<string.h>

#include	"getpty.hxx"

int
getpty(int openmode, char* &mastername)
{
	int     	fdes;		/* file descriptor */
	DIR		*dir;		/* PTYDIR directory */
	struct	direct	*file;		/* entry from the directory */
	struct	stat	statbuf;
	char    	ptyfull[MAX_PTYNAME];	/* Full name */
	static	char	ptym[DIRSIZ+1];

	dir = opendir(PTYM_DIR);

	if (dir == NULL)
		return -1;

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

		mastername = ptym;
		return fdes;
	}

	/* Ran out of directory entries, and could not find an unused pty */
	errno = 0;
	return -1;
}
