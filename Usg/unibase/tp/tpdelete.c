/*
 *	Transaction processor
 *	delete a record
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_delete(rec,l)
Record	*rec;
link	l;
{
	tp_chp(RECMAG,rec);
	if (rec->rec_link && rec->rec_link != l)
		tp_put(rec);
	vl_trunc(rec->rec_r->r_file.r_vfile,l);
	rec->rec_link = 0;
}
