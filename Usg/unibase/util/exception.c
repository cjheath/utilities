#include	"unibase.h"
/*
 *	Exception handling
 */
#define E_LEVELS	15
#define E_GPS		25

jmp_buf _ex_stk[E_LEVELS];	/* The catching stack */
short	_ex_cnt;		/* Stack pointer */
char	*_ex_name;		/* The object which caused the exception */

extern	char	*sys_errlist[];
#include	"dberrs.c"

char	**_ex_gps[E_GPS] = {	/* Name lists of exception groups */
	0,
	sys_errlist,		/* System i/o messages */
	0,
	__dberrs,		/* db system errors */
	0,
};
char	*__gascii();

void
raise(c,s)
char	*s;
{
	register g,n;
	register char *p;
	static	old = 0;
	char	gn[4];

	if (c == -1) {
		c = old;
		s = 0;
	} else
		old = c;

	_ex_cnt--;
	if (s)
		_ex_name = s;
	if (!c)
		return;
	if (_ex_cnt >= 0)
		longjmp(_ex_stk[_ex_cnt],c);
	/*
	 *	There's no-one to catch this exception
	 *	Print a message and bomb out
	 */
	g = (c >> 8) & 0177;	/* Exception group code */
	n = c & 0377;		/* Exception number */
	if (g < E_GPS && _ex_gps[g])
		p = _ex_gps[g][n];
	else
		p = 0;
	if (_ex_name)
		write(2,_ex_name,strlen(_ex_name)),
		write(2,": ",2);
	if (p)
		write(2,p,strlen(p));
	else {
		write(2,"Exception ",10);
		write(2,__gascii(gn,g),3);
		write(2,";",1);
		write(2,__gascii(gn,n),3);
	}
	write(2,"\n",1);
	exit(1);
}

ex_group(g,p)
short	g;
char	**p;
{
	if (g < E_GPS)
		_ex_gps[g] = p;
}

char *
__gascii(a,g)
char	*a;
short	g;
{
	register i;
	for (i = 2; i >= 0; i--) {
		a[i] = g%10 + '0';
		g /= 10;
	}
	a[3] = '\0';
	return a;
}
