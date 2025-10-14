#include	"unibase.h"

/*
 *	Locking routines
 */

mklock(lok,name,fd)
lock	*lok;
char	*name;
{
#ifdef	KLOCKING
	*lok = fd;
#else
	*lok = mkfname(name,"",".lok");
#endif
}

setlock(lok)
lock	*lok;
{
#ifdef	LOCKING
#ifdef	KLOCKING
	/* Whatever may be appropriate here ... eg */
	writelock(*lok);
#else
	register f;

	while ((f = creat(lok,0444)) < 0)
		sleep(1);
	close(f);
#endif
#endif
	return 1;
}

clrlock(lok)
lock	*lok;
{
#ifdef	LOCKING
#ifdef	KLOCKING
	/* Eg */
	unlock(*lok);
#else
	unlink(lok);
#endif
#endif
}
