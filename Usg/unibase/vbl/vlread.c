/*
 *	Variable length record files
 */
#include	"vbl.h"

unsigned
vl_read(v,l,d,max)
VFILE	*v;
link	l;
var	*d;
unsigned max;
{
	vlink	vl;
	int	r;

	vl_lock(v);
	vl_lget(v,&vl,l);	/* Get link file record "l" */
	if (max && vl.v_size) {
		if (vl.v_size < max)
			max = vl.v_size;
		/* Read the data */
		lseek(v->v_dfd,vl.v_adr,0);
		r = read(v->v_dfd,d,max);
		if (r < 0)
			raise(class(ERRNO,errno),v->v_dname);
		if (r != max)	/* Read was truncated by eof ! */
			raise(E_CORRUPT,v->v_dname);
	}
	vl_ulock(v);
	return vl.v_size;	/* Return actual record size */
}
