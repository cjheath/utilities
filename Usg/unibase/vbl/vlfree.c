/*
 *	Variable length record files
 */
#include	"vbl.h"

/*
 *	Free the space associated with the vlink passed
 */
void
vl_free(v,vl)
VFILE	*v;
vlink	*vl;
{
	register unsigned i,j,k,o;
	link	adr;
	link	atab;

	j = vl_clicks(v,vl->v_size);
	adr = vl->v_adr;
	vl->v_size = 0;
	vl->v_adr = 0;
	if (j == 0)
		return;
	/* Read atab */
	atab = adr - (adr - sizeof(v->v_h))
			 % (sizeof(vl_atab) + MAXSIZ(v));
	vl_getatab(v,atab);

	k = (adr - sizeof(vl_atab) - atab) / MINSIZ(v);
	/* Clear j bits from kth bit in vl_atab */
	o = k/BPUS;
	i = j/BPUS;
	if (j < BPUS)
		vl_atab[o] &= ~getmask(k%BPUS,j);
	else
		while (i > 0)
			vl_atab[o+ --i] = 0;
	/* Rewrite allocation table */
	vl_putatab();
}
