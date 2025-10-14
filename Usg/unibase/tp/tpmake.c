/*
 *	Transaction processor
 *	Make a relation
 *	given the relation structures
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

Record *
tp_make(dir,rel,r)
char	*dir, *rel;
Relation	*r;
{
	Relation	*s, *t;
	Record		*rec;
	char		*rname;
	int		f;
	int		sz;
	int		tp_kcmp();

	rname = mkfname(rel,dir,"");
	for (s = open_rel; s; s = s->r_next)
		if (strcmp(rname,(t = s)->r_name) == 0)
			return 0;

	/* Create the relation descriptor file */
	if ((f = creat(rname,0666)) < 0)
		raise(class(ERRNO,errno),rname);
	sz = r->r_nattr * sizeof(Attrib);
	if (write(f,r,sizeof(*r)) != sizeof(*r)
	 || write(f,r->r_attr,sz) != sz)
		raise(class(ERRNO,errno),rname);
	close(f);

	/* Create the data and index files */
	r->r_file.r_vfile = vl_creat(rname,(r->r_rmax+7)/8);
	r->r_bt = bt_creat(rname,tp_kcmp);
	r->r_next = 0;		/* Link in to list */
	t->r_next = r;
	r->r_open = 1;
	r->r_name = rname;

	rec = (Record *)malloc(sizeof(Record));
	rec->rec_magic = RECMAG;
	rec->rec_link = (link)0;
	rec->rec_data = (var *)malloc(r->r_rmax);
	rec->rec_key = (var *)malloc(r->r_kmax);
	rec->rec_fsize = (tiny *)malloc(r->r_nattr * sizeof(tiny));
	rec->rec_ksize = (tiny *)malloc(r->r_nindex * sizeof(tiny));
	rec->rec_r = r;
	return rec;
}
