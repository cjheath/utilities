/*
 *	Variable length record files
 */
#include	"vbl.h"

unsigned short	vl_atab[ATABSIZ];
link		vl_aatab = -1L; 	/* address of current atab */
VFILE		*vl_vatab;		/* VFILE associated with */

VFILE *
vl_open(name)
char *name;
{
	VFILE	*v = (VFILE *)malloc(sizeof(VFILE));

	v->v_lname = mkfname(name,"",".lnk");
	v->v_dname = mkfname(name,"",".dta");
	v->v_magic = VL_MAGIC;

	if ((v->v_dfd = open(v->v_dname,RWMODE)) < 0)
		raise(class(ERRNO,errno),v->v_dname);
	if ((v->v_lfd = open(v->v_lname,RWMODE)) < 0)
		raise(class(ERRNO,errno),v->v_lname);
#ifdef	LOCKING
	mklock(&v->v_lock,v->v_dname,v->v_dfd);
/*
diag("vlopen, v at %x, lock at %x, lockf at %x",v,&v->v_lock,v->v_lock);
*/
#endif
	v->v_lockd = 0;
	return v;
}
