
/*
 *	Transaction processor
 *	Clean out a record
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_clean(rec)
Record	*rec;
{
	register i,n;
	register var *p, *e;

	rec->rec_link = 0;
	for (i = 0, n = rec->rec_r->r_nattr; i < n; i++)
		rec->rec_fsize = 0;	/* Clear field sizes */
	for (i = 0, n = rec->rec_r->r_nindex; i < n; i++)
		rec->rec_ksize = 0;	/* Clear key sizes */
	rec->rec_changes = 0;		/* Say no changes */
	p = rec->rec_data;
	e = p + rec->rec_r->r_rmax;
	while (p < e)			/* Clear out record */
		*p++ = 0;
	p = rec->rec_key;
	e = p + rec->rec_r->r_kmax;
	while (p < e)			/* Clear out key data */
		*p++ = 0;
}
