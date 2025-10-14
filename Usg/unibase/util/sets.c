/*
 *	Set manipulation support functions
 */
#include	"sets.h"

_setunion(s,t,u,z)		/* s = t union u */
unsigned short *s,*t,*u;
int	z;
{
	register unsigned short j,c,i,*o;

	o = s;
	c = 0;
	for (i = 0; i < z; i+= BPUS) {
		*++o = *++t | *++u;
		for (j = 01; j != 0; j<<=1)
			if(j & *o)
				c++;
	}
	*s = c;
}

_setinter(s,t,u,z)		/* s = t intersection u */
unsigned short *s,*t,*u;
int	z;
{
	register unsigned short j,c,i,*o;

	o = s;
	c = 0;
	for (i = 0; i < z; i+= BPUS) {
		*++o = *++t & *++u;
		for (j = 01; j != 0; j<<=1)
			if(j & *o)
				c++;
	}
	*s = c;
}

_setzero(s,z)			/* zero a set */
unsigned short *s;
int	z;
{
	register i;
	for (i = 0; i <= z; i += BPUS)
		*s++ = 0;
}

_setempty(s,z)		/* Say if a set is empty */
unsigned short *s;
int	z;
{
	register i, c = 0;
	for (i = 0; i < z; i += BPUS)
		c |= *s++;
	return !c;
}
