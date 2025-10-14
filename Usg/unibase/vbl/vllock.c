/*
 *	Variable length record files
 */
#include	"vbl.h"

void
vl_lock(v)
VFILE	*v;
{
	vl_chp(v);
	if (v->v_lockd++)
		return;
#ifdef	LOCKING
	setlock(v->v_lock);
#endif
	/* Read file header */
	lseek(v->v_dfd,0L,0);
	if (read(v->v_dfd,&v->v_h,sizeof(v->v_h)) != sizeof(v->v_h))
		raise(class(ERRNO,errno),v->v_dname);
	if (v->v_h.v_hmagic != VL_MAGIC)	/* Not magic */
		raise(E_NMAGIC,v->v_dname);
	v->v_hchd = 0;
}

vl_ulock(v)
VFILE	*v;
{
	vl_chp(v);
	if (!--v->v_lockd) {
		if (v->v_hchd) {
			/* Write file header */
			lseek(v->v_dfd,0L,0);
			if (write(v->v_dfd,&v->v_h,sizeof(v->v_h))
					!= sizeof(v->v_h))
				raise(class(ERRNO,errno),v->v_dname);
			v->v_hchd = 0;
#ifdef	LOCKING
			vl_aatab = -1L;
#endif
		}
#ifdef	LOCKING
		clrlock(v->v_lock);
#endif
	}
}
