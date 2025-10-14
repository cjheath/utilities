/*
 *	Variable length record files
 */
#include	"vbl.h"

/*
 *	Write the record "data" which is already associated with the
 *	vlink "l", for "size" bytes.
 */
vl_write(v,l,data,size)
VFILE	*v;
link	l;
var	*data;
unsigned size;
{
	link	la;
	vlink	vl;
	unsigned os;
	long	r;

	vl_lock(v);
	/* Get link file record "l" */
	la = vl_lget(v,&vl,l);
#ifdef	VL_REUSE
	if (!vl.v_size)
		raise(E_BADLNK,v->v_dname);
#endif
	os = vl.v_size;

	if (vl_clicks(v,size) != vl_clicks(v,os)) {
		/* Reallocate */
		vl_free(v,&vl);
		vl_alloc(v,size,&vl);
	}
	if (size != os) {
		vl.v_size = size;
		vl_lput(v,&vl,la);
	}
	/* adjust record count */
	r = v->v_h.v_rcnt;
	if (os)
		v->v_h.v_rcnt--;
	if (size) {
		v->v_h.v_rcnt++;
		lseek(v->v_dfd,vl.v_adr,0);	/* Write the record */
		if (write(v->v_dfd,data,size) != size)
			raise(class(ERRNO,errno),v->v_dname);
	}
	if (r != v->v_h.v_rcnt)
		v->v_hchd = 1;
	vl_ulock(v);
}
