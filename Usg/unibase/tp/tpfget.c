/*
 *	Transaction processor
 *	Get a field value
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_fget(rec,fno,data)
Record	*rec;
int	fno;
var	*data;
{
	Relation	*r;
	Attrib		*a;

	tp_chp(RECMAG,rec);
	r = rec->rec_r;
	/* Check that attribute is open */
	if (fno <= 0 || fno >= r->r_nattr || r->r_attr[fno].a_flag&TPREAD)
		raise(E_NOTOPEN,r->r_name);
	/* Copy back the field */
	fno--;
	a = r->r_attr+fno;
	copy(data,rec->rec_data+a->a_offs,rec->rec_fsize[fno]);
	return rec->rec_fsize[fno];
}
