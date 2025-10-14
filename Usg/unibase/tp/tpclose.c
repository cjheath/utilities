/*
 *	Transaction processor
 *
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"
#include	"vbl.h"
#include	"bt.h"

tp_close(rec)
Record	*rec;
{
	Relation	*r, *s;

	tp_chp(RECMAG,rec);
	if (rec->rec_link)	/* Flush out record */
		tp_put(rec);
	r = rec->rec_r;
	free(rec->rec_data);
	free(rec->rec_key);
	free(rec->rec_fsize);
	free(rec->rec_ksize);
	free(rec);
	if (--r->r_open == 0) {	/* Close relation */
		vl_close(r->r_file.r_vfile);
		bt_close(r->r_bt);
		free(r->r_attr);
		free(r->r_name);
		/* Unhook r from open relations list */
		for (s = open_rel; s->r_next != r; s = s->r_next)
			;
		s->r_next = r->r_next;
		free(r);
	}
}
