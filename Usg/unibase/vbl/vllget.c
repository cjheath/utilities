/*
 *	Variable length record files
 */
#include	"vbl.h"

/*VARARGS*/
link
vl_lget(v,vl,l)
VFILE	*v;
vlink	*vl;
link	l;
{
	link la;

	vl_chp(v);
	if (vl == 0)
		return 0L;
	if (l < 1 || l >= v->v_h.v_vlnext)
		raise(E_BADLNK,v->v_dname);
	la = (link)(sizeof(vlink) * l);

	lseek(v->v_lfd,la,0);
	if (read(v->v_lfd,vl,sizeof(vlink)) != sizeof(vlink))
		raise(class(ERRNO,errno),v->v_dname);
	return la;
}

vl_lput(v,vl,la)
VFILE	*v;
vlink	*vl;
link	la;
{
	lseek(v->v_lfd,la,0);
	if (write(v->v_lfd,vl,sizeof(vlink)) != sizeof(vlink))
		raise(class(ERRNO,errno),v->v_lname);
}

vl_chp(v)
VFILE	*v;
{
	if (v->v_magic != VL_MAGIC) {
printf("magic is %x, want %x\n",v->v_magic,VL_MAGIC);
		raise(E_BADPTR,"vl");
	}
}
