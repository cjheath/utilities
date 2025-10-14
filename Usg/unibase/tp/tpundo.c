/*
 *	Transaction processor
 *	Undo any changes made to this current record
 *	and reread the record.
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_undo(rec)
Record	*rec;
{
	link	l;

	tp_chp(RECMAG,rec);
	if ((l = rec->rec_link) == 0)	/* No current record */
		return 0;
	/* Wipe out all memory of this record */
	tp_clean(rec);
	return tp_get(rec,l);
}
