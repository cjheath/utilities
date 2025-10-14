/*
 *	Transaction processor
 *	Add a new record
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_new(rec)
Record	*rec;
{
	tp_chp(RECMAG,rec);
	if (rec->rec_link)
		tp_put(rec);
	tp_clean(rec);
	rec->rec_link = vl_addrec(rec->rec_r->r_file.r_vfile,"",0);
}
