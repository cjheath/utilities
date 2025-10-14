/*
 *	Variable length record file create
 */
#include	"vbl.h"

VFILE	*vl_open();

VFILE *
vl_creat(name,minsiz)
char *name;
unsigned minsiz;
{
	register f;
	register char	*l;
	static	VFILE	v = {
		VL_MAGIC,	0,0,
		0,0,		0,0,
		0, {	VL_MAGIC, 0, 0, 0 ,1
#ifdef	VL_REUSE
			,0
#endif
		}
	};
	static	vlink	vl;

/*	v.v_h.v_hmagic = VL_MAGIC;
	v.v_h.v_rcnt = 0;
	v.v_h.v_vlnext = 1;
*/
	v.v_h.v_minsiz = minsiz;
	v.v_h.v_dfsize = sizeof(v.v_h);
#ifdef	VL_REUSE
	v.v_h.v_vlfree = -1;
#endif
	l = mkfname(name,"",".dta");
	if ((f = creat(l,CRMODE)) < 0)
		raise(class(ERRNO,errno),l);
	write(f,&v.v_h,sizeof(v.v_h));
	close(f);
	free(l);

	l = mkfname(name,"",".lnk");
	if ((f = creat(l,CRMODE)) < 0)
		raise(class(ERRNO,errno),l);
	write(f,&vl,sizeof(vlink));	/* Link 0 */
	close(f);
	free(l);

	return vl_open(name);
}
