/*
 *	Variable length record files
 */
#include	"vbl.h"

vl_getatab(v,fadr)
VFILE	*v;
link	fadr;
{
	register r;

	if (vl_aatab != fadr || vl_vatab != v) {
		lseek(v->v_dfd,fadr,0);
		r = read(v->v_dfd,vl_atab,sizeof(vl_atab));
		if (r != sizeof(vl_atab))	/* Not all or any read */
			raise(class(ERRNO,errno),v->v_dname);
		vl_aatab = fadr;
		vl_vatab = v;
	}
}

vl_putatab()
{
	lseek(vl_vatab->v_dfd,vl_aatab,0);
	if (write(vl_vatab->v_dfd,vl_atab,sizeof(vl_atab)) != sizeof(vl_atab))
		raise(class(ERRNO,errno),vl_vatab->v_dname);
}
