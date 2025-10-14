#include	"bt.h"

/*
#define bsize(B)	(((char *)&B->b_i[B->b_nitems])-((char *)B))
#define hbsize(B)	(((char *)&B->b_i[BT_M])-((char *)B))
*/
#define bsize(a)	(sizeof(*BB))
#define hbsize(a)	bsize(a)

int	bt_cbuf;	/* current buffer */

struct	btreeb	bt_bp[2];
struct	btreeb	*BB= &bt_bp[0];
b_ndx	bt_blk[2];	/* Last block read or written */
BTREE	*bt_bt[2];	/* BTREE it belongs to */

long	lseek();

BTREE *
bt_open(name,cmp)
char *name;
int	(*cmp)();
{
	BTREE	*b;
	char	*malloc();

	if ((b = (BTREE *)malloc(sizeof(BTREE))) == 0)
		raise(class(ERRNO,errno),"bt_open");
	b->b_name = name = mkfname(name,"",".bt");
	b->b_bmagic = BT_MAGIC;
	b->b_hchd = 0;
	b->b_level = -1;
	b->b_compare = cmp;
	if ((b->b_fd = open(name,RWMODE)) < 0)
		raise(class(ERRNO,errno),name);
#ifdef	DEBUG
printf("bt_open: open ok, fd=%d,b=%x\n",b->b_fd,b);
#endif
#ifdef	LOCKING
	mklock(&b->b_lock,name,b->b_fd);
#else
	b->b_lock = 0;
#endif
	return b;
}

/*
 * Mark the current buffer for writing.
 */
bt_write(b,bn)
register BTREE	*b;
b_ndx	bn;
{
	long	lp;
	register s;
#ifdef DEBUG
printf("bt_write: block %d,buf %d\n",bn,bt_cbuf);
#endif
	if (bn < 1)
		raise(E_CORRUPT,b->b_name);
	bt_blk[bt_cbuf] = bn;
	bt_bt[bt_cbuf] = b;
	lp = (long) BTBSIZ * (long) bn;
	s = bsize(BB);
#ifdef DEBUG
printf("write %d bytes,fd %d\n",s,b->b_fd);
#endif
	void lseek(b->b_fd,lp,0);
	if (write(b->b_fd,(char *)BB,s) != s)
		raise(class(ERRNO,errno),b->b_name);
}

void
bt_read(b,bn)
register BTREE	*b;
b_ndx	bn;
{
	register i;
	long lp;

#ifdef DEBUG
printf("read: block %d\n",bn);
#endif
	if (bn < 1)
		raise(E_CORRUPT,b->b_name);
	/*
	 * See if block is cached
	 */
	for (i = 0; i < 2; i++)
		if (bn == bt_blk[i] && b == bt_bt[i]) {
			bt_cbuf = i;
			BB = &bt_bp[i];
#ifdef DEBUG
printf("btread: block %d, found in buf %d\n",bn,i);
#endif
			return;
		}
	/*
	 * Not found - change buffers and read the block
	 */
	bt_cbuf = bt_cbuf ? 0 : 1;
	bt_blk[bt_cbuf] = bn;
	bt_bt[bt_cbuf] = b;
	BB = &bt_bp[bt_cbuf];
#ifdef DEBUG
printf("btread: into buf %d,fd=%d\n",bt_cbuf,b->b_fd);
#endif

	lp = (long)BTBSIZ * (long)bn;

	void lseek(b->b_fd,lp,0);
	if (read(b->b_fd,(char *)BB,hbsize(BB)) < 0)
		raise(class(ERRNO,errno),b->b_name);
	if (BB->b_nitems < 0 || BB->b_nitems > BT_M)
		raise(E_CORRUPT,b->b_name);
}

bt_close(b)
BTREE *b;
{
	bt_chp(b);
	if (b->b_lockd) {
		b->b_lockd = 1;
		bt_ulock(b);
	}
#ifdef	LOCKING
	freelock(b->b_lock);
#endif
	void close(b->b_fd);
	free(b->b_name);
	free((char *)b);	/* free the memory */
}

bt_lock(b)
register BTREE *b;
{
	bt_chp(b);
	if (!b->b_lockd++) {
#ifdef	LOCKING
		setlock(b->b_lock);
#endif
		if (!b->b_hchd) {
				/* Not during a creat */
			void lseek(b->b_fd,0L,0);
			if (read(b->b_fd,(char *)&b->b_h,sizeof(b->b_h))
					!= sizeof(b->b_h))
				raise(class(ERRNO,errno),b->b_name);
#ifdef	DEBUG
printf("bt_lock: read header\n");
#endif
			b->b_hchd = 0;
		}
		if (b->b_h.b_magic != BT_MAGIC)
			raise(E_NMAGIC,b->b_name);
#ifdef	DEBUG
printf("bt_lock: root %u, depth %d, next %u, free %u\n",
	b->b_h.b_root, b->b_h.b_depth, b->b_h.b_next,b->b_h.b_free);
#endif
	}
}

bt_ulock(b)
register BTREE *b;
{
	bt_chp(b);
	if (!b->b_lockd)
		raise(E_NLOCK,b->b_name);
	if (b->b_lockd-- == 1) {
		if (b->b_hchd) {
			void lseek(b->b_fd,0L,0);
			if (write(b->b_fd,(char *)&b->b_h,sizeof(b->b_h))
					!= sizeof(b->b_h))
				raise(class(ERRNO,errno),"bt_ulock");
			b->b_hchd = 0;
#ifdef DEBUG
printf("bt_ulock: Updating header\n");
#endif
		}
		b->b_level = -1;
#ifdef LOCKING
		/* zap buffers */
		bt_blk[0] = bt_blk[1] = 0;
		clrlock(b->b_lock);
#endif
	}
}

bt_chp(b)
BTREE	*b;
{
	if (b->b_bmagic != BT_MAGIC)
		raise(E_BADPTR,(char *)0);
}
