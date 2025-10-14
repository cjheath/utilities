/*
 *	Transaction processor
 *	Locking
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_lock(rec)
Record	*rec;
{
	tp_chp(RECMAG,rec);
}

tp_ulock(rec)
Record	*rec;
{
	tp_chp(RECMAG,rec);
}
