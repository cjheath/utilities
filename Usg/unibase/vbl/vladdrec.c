/*
 *	Variable length record files
 */
#include	"vbl.h"

link
vl_addrec(v,data,size)
VFILE	*v;
var	*data;
unsigned size;
{
	vlink	vl;
	link	l;

	vl_lock(v);
#ifdef	HOBBLE
	if (v->v_h.v_rcnt > HOBBLE) {
		vl_ulock(v);
		return 0L;
	}
#endif
	vl_alloc(v,size,&vl);

#ifdef	VL_REUSE
	if (v->v_h.v_vlfree != -1L) {		/* Use a free vlink */
		vlink	fl;

		vl_lget(v,&fl,l = v->v_h.v_vlfree);
		v->v_h.v_vlfree = fl.v_adr;
	} else
#endif

	/* Make a new vlink */
	vl_lput(v,&vl,sizeof(vlink)*(l = v->v_h.v_vlnext++));

	vl_write(v,l,data,size);

	vl_ulock(v);
	return l;
}
