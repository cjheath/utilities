/*
 *	Transaction processor
 *	Put the current record.
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_put(rec)
Record	*rec;
{
	Relation	*r;
	Attrib		*a;
	Key		key;
	var		*p, *q;
	register	i, s, k;

	tp_chp(RECMAG,rec);
	r = rec->rec_r;
	if (rec->rec_link == (link)0)
		return;		/* No current record */
	if (rec->rec_changes == 0)
		goto out;
	p = tp_rbuf;		/* Packing buffer */
	/*
	 *	Pack the record, updating indices
	 */
	for (k = i = 0, a = r->r_attr; i < r->r_nattr; i++, a++) {
		q = rec->rec_data + a->a_offs;
		s = rec->rec_fsize[i];
		if (a->a_flag & TPINDEX) {
		    /*
		     *	Has data changed ?
		     */
		    if (rec->rec_ksize[k] != s
		     || cmp(q,rec->rec_key + a->a_key,s) != 0) {
			/* Make btree key on rec->rec_key data */
			tp_makekey(&key,rec->rec_key+a->a_key,rec->rec_ksize[k],
				k,rec->rec_link,a->a_domain);

			/* Delete it */
			if (bt_find(r->r_bt,&key,BTKSIZ))
printf("tpput:key not found\n");
				bt_delete(r->r_bt);

			/* Make Btree key on 'q' data */
			tp_makekey(&key,q,s,k,rec->rec_link,
				a->a_domain);

			/* Insert it */
			if (!bt_add(r->r_bt,key,BTKSIZ))
printf("tpput:add failed\n");
		    }
		    k++;	/* Next indexed field */
		}
		*p++ = s;
		while (s--)	/* Copy data into packed record */
			*p++ = *q++;
	}
	vl_write(r->r_file.r_vfile,rec->rec_link,tp_rbuf,p-tp_rbuf);

out:	tp_clean(rec);
	rec->rec_link = 0;
}
