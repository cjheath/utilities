#include	"bt.h"

BTREE *
bt_creat(name,cmp)
char	*name;
int	(*cmp)();
{
	register BTREE *bb;
	register char *n = mkfname(name,"",".bt");
	register f = creat(n,0666);
	static BTREE b;

	if (f < 0)
		raise(class(ERRNO,errno),n);
	b.b_h.b_magic = BT_MAGIC;
	b.b_h.b_root = 1;
	b.b_h.b_depth = 1;
	b.b_h.b_next = 2;
	b.b_h.b_free = 0;	       /* free list */
	if (write(f,&b.b_h,sizeof(b.b_h)) != sizeof(b.b_h))
		raise(class(ERRNO,errno),n);

	b.b_fd = f;
	b.b_name = n;	/* In case of exception */
	BB->b_nitems = BB->b_ch0 = 0;
	bt_write(&b,1);
	void close(f);
	free(n);

	bb = bt_open(name,cmp);
	return bb;
}
