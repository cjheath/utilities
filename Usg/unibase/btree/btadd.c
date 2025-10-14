#include "bt.h"

bt_add(b,ky,size)
register BTREE	*b;
register var	*ky;
{
	register b_ndx	node;
	register i;
	register j;
	register k;
	static struct btreei key, lastitem;	     /* for insertion */

#ifdef DEBUG
printf("bt_add: Adding '%s' !\n",ky.b_key);
#endif
	bt_lock(b);
	if (bt_find(b,ky,size)) {
		bt_ulock(b);
		return 0;
	}
	copy(key.b_key,ky,BTKSIZ);
	key.b_child = 0;	       /* make sure */
	node = b->b_path[b->b_level];	/* leaf node to insert in */
					/* already in memory */
loop:
	/*
	 * insert the "key"
	 */
	j = b->b_ptr[b->b_level];
	for (i=BB->b_nitems-1; i >= j; i--) {
		if (i == BT_M-1)
			strassgn(lastitem,BB->b_i[i]);	/* save this away! */
		else
			strassgn(BB->b_i[i+1],BB->b_i[i]);
	}
	if (j == BT_M)
		strassgn(lastitem,key); 	/* insert at end */
	else
		strassgn(BB->b_i[j],key);
	/*
	 * Do we need to split
	 */
	if (++BB->b_nitems <= BT_M) {	/* The new item fits */
		bt_write(b,node);
		bt_ulock(b);
		return 1;
	}
	/* split the node */
	j = BB->b_nitems;
	BB->b_nitems = j/2;
	bt_write(b,node);		/* write the left sibling */

	strassgn(key,BB->b_i[j/2]);		/* insert this in parent */
	/*
	 * Make the right sibling
	 */
	for (i=0, k=j/2+1; k < BT_M ; i++,k++ ) /* shift data down */
		strassgn(BB->b_i[i],BB->b_i[k]);
	strassgn(BB->b_i[i],lastitem);
	BB->b_ch0 = key.b_child;
	BB->b_nitems = ++i;
	/*
	 * allocate a new btree block and write right sibling to it
	 */
	bt_write(b,key.b_child = bt_alloc(b));
	/*
	 * Now insert the new "key" into parent
	 */
	if (--b->b_level >= 0) {
		bt_read(b,node=b->b_path[b->b_level]);	/* reread parent */
		goto loop;
	}
	/*
	 * Split the root, increase the depth
	 */
	BB->b_nitems = 1;
	BB->b_ch0 = node;
	strassgn(BB->b_i[0],key);
	bt_write(b,b->b_h.b_root = bt_alloc(b));
	b->b_h.b_depth++;
	b->b_hchd = 1;

	bt_ulock(b);
	return 1;
}
/*
 * Allocate a new block of file space.
 */
b_ndx
bt_alloc(b)
register BTREE *b;
{
	register b_ndx bn;

	bt_lock(b);
	if (bn=b->b_h.b_free) {
		/* Unchain the block from free list */
		void lseek(b->b_fd,(long)BTBSIZ*(long)bn,0);
		void read(b->b_fd,(char *)&b->b_h.b_free,sizeof(b_ndx));
#ifdef	DEBUG
printf("bt_alloc: got block %u from free, list=%u\n",bn,b->b_h.b_free);
#endif
	} else {
		if (b->b_h.b_next >= BT_MXB)
			raise(E_FBIG,b->b_name);
		bn = b->b_h.b_next++;
#ifdef	DEBUG
printf("bt_alloc: got blk %u from end, new end=%u\n",bn,b->b_h.b_next);
#endif
	}
	b->b_hchd = 1;
	bt_ulock(b);
	return bn;
}
