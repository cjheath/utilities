/*
 *	Variable length record files
 */
#include	"vbl.h"

void
vl_alloc(v,size,vl)
VFILE	*v;
unsigned size;
vlink	*vl;
{
	register unsigned i,j,l,o;
	register k,m;
	long	sbsize = sizeof(vl_atab) + MAXSIZ(v);
	link	fadr;

	vl->v_adr = 0;
	vl->v_size = 0;		/* for vladdrec so rcnt gets adjusted */
	if (size == 0)
		return;
	j = i = vl_clicks(v,size);
	/*
	 *	Search from last super buddy down
	 */
	fadr = v->v_h.v_dfsize-sizeof(v->v_h)-sizeof(vl_atab);
	if (fadr <= 0)
		goto newb;	/* No superbuddys made yet */
	fadr = sizeof(v->v_h) + fadr/sbsize * sbsize;

	for (; fadr >= sizeof(v->v_h); fadr -= sbsize) {
		/* Read the allocation map */
		vl_getatab(v,fadr);
		/*
		 * Look for i consecutive bits clear
		 * on an i-bit boundary.
		 */
		for (l = 0, k = -1; l < ATABSIZ*BPUS; l += i) {
			o = l/BPUS;
			if (i >= BPUS) {
				m = i/BPUS;	/* No of words to look at */
				while (m >= 0)
					if (vl_atab[o+ m--] != 0)
						goto fail;
			} else {
				if (vl_atab[o] == ~0) { /* speed up search */
					l = l - (l%BPUS) + BPUS;
					continue;
				} else {
					m = getmask(l%BPUS,i);
					if ((m & ~vl_atab[o]) != m)
						continue;
				}
			}
			k = l;
			break;
		fail:	;
		}

		if (k != -1)	/* found at k */
			goto alloc;
	}
	/*
	 *	Allocate a new buddy on end of file
	 */
	/* free the entire buddy */
newb:
	for (i = 0; i < ATABSIZ; i++)
		vl_atab[i] = 0;
	k = 0;
	fadr = v->v_h.v_dfsize;
	v->v_h.v_dfsize += sbsize;
	v->v_hchd = 1;		/* Rewrite header */
	vl_aatab = fadr;
	vl_vatab = v;
	/*
	 *	Allocate the j click block at k in current free map
	 */
alloc:	o = k/BPUS;		/* number of words to k */
	i = j/BPUS;		/* number of whole words to allocate */
	if (j < BPUS)
		vl_atab[o] |= getmask(k%BPUS,j);
	else
		while (i > 0)
			vl_atab[o+ --i] = ~0;
	vl_putatab();
	vl->v_adr = fadr + sizeof(vl_atab) + (long)k * MINSIZ(v);
/*
diag("vlalloc adr %D = fadr %D + atabsiz %d + k %d * %d MINSIZ(v)",
		vl->v_adr, fadr, sizeof(vl_atab), k, MINSIZ(v));
*/
}

/*
 *	Return the number of ms blocks
 *	for a buddy to contain s bytes.
 */
unsigned
vl_clicks(v,s)
VFILE	*v;
unsigned s;
{
	register unsigned t = MINSIZ(v);

	if (s == 0)
		return 0;	/* A deletion */
	if (s > MAXSIZ(v))	/* Too large */
		raise(E_BADARG,v->v_dname);
	while (t < s)
		t <<= 1;
	return t/MINSIZ(v);
}
