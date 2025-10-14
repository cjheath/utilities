/*
 *	Transaction processor
 *
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_fopen(rec,fnam)
Record	*rec;
char	*fnam;
{
	Relation	*r;
	Attrib		*a, *e;

	tp_chp(RECMAG,rec);
	r = rec->rec_r;
	a = r->r_attr;
	e = a + r->r_nattr;
	for (; a < e; a++)
		if (strncmp(a->a_name,fnam,NAMSIZ) == 0) {
			/* Allow anything at present */
			a->a_flag |= (TPWRITE|TPREAD);
			return a - r->r_attr + 1;
		}
	return 0;
}
