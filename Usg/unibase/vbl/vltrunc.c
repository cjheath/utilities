/*
 *	Variable length record files
 */
#include	"vbl.h"

vl_trunc(v,l)
VFILE	*v;
link	l;
{
#ifndef VL_REUSE
	vl_write(v,l,"",0);
#else
	link	la;
	vlink	vl;

	vl_lock(v);
	/* Read the vlink */
	la = vl_lget(v,&vl,l);
	if (vl.v_size != 0) {
		vl_free(v,&vl);

		vl.v_adr = v->v_h.v_vlfree;
		v->v_h.v_vlfree = l;
		vl.v_size = 0;
		vl_lput(v,&vl,la);

		v->v_h.v_rcnt--;
		v->v_hchd = 1;
	}
	vl_ulock(v);
#endif
}
