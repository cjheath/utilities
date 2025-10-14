/*
 *	Transaction processor
 *	Open a relation
 */
#define	EXTERN
#include	"unibase.h"
#include	"tp.h"
#include	"bt.h"
#include	"vbl.h"

Record *
tp_open(dir,rel,mode)
char	*dir, *rel;
{
	Relation	*r, *t;
	Record		*rec;
	char		*rname;
	int		f;
	int		s;
	int		tp_kcmp();

	rname = mkfname(rel,dir,"");
	for (r = open_rel; r; r = r->r_next)
		if (strcmp(rname,(t = r)->r_name) == 0) {
			free(rname);
			goto attach;	/* Already open */
		}

	if ((f = open(rname,0)) < 0)
		raise(class(ERRNO,errno),rname);
	r = (Relation *)malloc(sizeof(*r));
	if (read(f,r,sizeof(*r)) != sizeof(*r)) {
		free(r);
		raise(E_CORRUPT,rname);
	}
	/* Read the attributes and index specs */
	s = r->r_nattr * sizeof(Attrib);
	r->r_attr = (Attrib *)malloc(s);
	if (read(f,r->r_attr,s) != s) {
		free(r->r_attr);
		free(r);
		raise(E_CORRUPT,rname);
	}
	close(f);

	r->r_file.r_vfile = vl_open(rname);
	r->r_bt = bt_open(rname,tp_kcmp);	/* Open the index */
	r->r_next = 0;				/* Link in to list */
	t->r_next = r;
	r->r_open = 0;
	r->r_name = rname;

attach:	/* Allocate the record and key space */
	rec = (Record *)malloc(sizeof(Record));
	rec->rec_magic = RECMAG;
	rec->rec_link = (link)0;
	rec->rec_data = (var *)malloc(r->r_rmax);
	rec->rec_key = (var *)malloc(r->r_kmax);
	rec->rec_fsize = (tiny *)malloc(r->r_nattr * sizeof(tiny));
	rec->rec_ksize = (tiny *)malloc(r->r_nindex * sizeof(tiny));
	rec->rec_r = r;
	r->r_open++;
	return rec;
}
