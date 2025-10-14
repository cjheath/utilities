/*
 *	Variable length record files
 */
#include	"vbl.h"

vl_close(v)
VFILE	*v;
{
	vl_chp(v);
	if (v->v_lockd) {
		v->v_lockd = 1;
		vl_ulock(v);
	}
	close(v->v_dfd);
	close(v->v_lfd);
#ifdef	LOCKING
	freelock(v->v_lock);
#endif
	free(v->v_lname);
	free(v->v_dname);
	v->v_magic = 0;
	free(v);
}
