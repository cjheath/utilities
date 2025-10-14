/*
 *	Transaction processor
 *	Put a value to a field
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_fput(rec,fno,data,size)
Record	*rec;
var	*data;
{
	Relation	*r;
	Attrib		*a;

	tp_chp(RECMAG,rec);
	r = rec->rec_r;
	/* Check that attribute is open */
	if (fno <= 0 || fno >= r->r_nattr || r->r_attr[fno].a_flag&TPWRITE)
		raise(E_NOTOPEN,r->r_name);
	fno--;
	a = r->r_attr + fno;
	if (a->a_domain & TPUNIQUE) {
		/* Check for uniqueness violation */
		;
	}
	if (size > a->a_msize)
		size = a->a_msize;
	/* Copy in the field */
	copy(rec->rec_data + a->a_offs,data,size);
	rec->rec_changes++;
	return size;
}
