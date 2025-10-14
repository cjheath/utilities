/*
 *	Variable length record files
 */
#include	"vbl.h"

vl_use(v,used,total)
VFILE	*v;
long	*used,*total;
{
	vlink	vl;

	vl_lock(v);
	*used = 0L;
	lseek(v->v_lfd,0L,0);
	while (read(v->v_lfd,&vl,sizeof(vlink)) == sizeof(vlink))
		*used += vl.v_size;
	*total = lseek(v->v_dfd,0L,2);	/* data file size */
	vl_ulock(v);
}
