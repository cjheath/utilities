/*
 *	Transaction processor
 *
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_get(rec,l)
Record	*rec;
link	l;
{
	Relation	*r;
	Attrib		*a;
	unsigned	rs, s;
	int		i;
	var		*p;

	tp_chp(RECMAG,rec);
	if (rec->rec_link)
		tp_put(rec);
	r = rec->rec_r;
	/*
	 *	Get record into unpacking buffer
	 */
	rs = vl_read(r->r_file.r_vfile,l,tp_rbuf,MAXRSIZ);
	if (rs > MAXRSIZ)
		rs = MAXRSIZ;
	/*
	 *	Unpack it into attributes
	 */
	a = r->r_attr;
	i = 0;
	for (p = tp_rbuf; i < r->r_nattr && p < tp_rbuf + rs;) {
		s = (unsigned)*p;
		if (s > a->a_msize)	/* Should we complain here ? */
			s = a->a_msize;
		copy(rec->rec_data + a->a_offs,p+1,s);
		if (a->a_flag&TPINDEX)	/* Save key info */
			copy(rec->rec_key + a->a_key,p+1,s);
		rec->rec_fsize[i++] = s;
		a++;
		p += (unsigned)(*p) + 1;
	}
	while (i < r->r_nattr)
		rec->rec_fsize[i++] = 0;
	rec->rec_changes = 0;
	return 1;
}
