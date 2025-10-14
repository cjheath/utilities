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
#define		PTYM_DIR	"/dev/ptym/"	/* directory of master ptys */
#define 	PTYS_DIR	"/dev/pty/"	/* directory of slave ptys */
#define		MAX_PTYNAME	100		/* max size of pty names */

int		getpty(int openmode, char* &mastername);
