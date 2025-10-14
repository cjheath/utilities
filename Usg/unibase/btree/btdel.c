#include "bt.h"

/*
 * After a call to bt_find, delete the key found.
 * Only meaningful if bt_find was successful.
 */
bt_delete(b)
register BTREE *b;
{
	register b_ndx node;
	register b_ndx parent;
	register i;
	register j;
	struct btreei item;

	bt_chp(b);
	if (!b->b_lockd)
		raise(E_NLOCK,b->b_name);
	if (b->b_level < 0)
		return 0;
	node = b->b_path[b->b_level];	/* node to delete from */
	i = b->b_ptr[b->b_level];	/* already in memory! */

	if (BB->b_ch0 != 0) {
		parent = node;
		j = i+1;
		b->b_ptr[b->b_level]++; 	/* adjust search stack */
		do {
			bt_sibling(b,j);
			bt_read(b,node=BB->b_i[j-1].b_child);
			b->b_path[++b->b_level] = node;
				/* Then take leftmost subtrees */
			j = b->b_ptr[b->b_level] = 0;
		} while (BB->b_ch0 != 0);

		strassgn(item,BB->b_i[0]);	/* save copy of successor */
		bt_read(b,parent);	/* go back to original node */
		item.b_child = BB->b_i[i].b_child;
		strassgn(BB->b_i[i],item);
		bt_write(b,parent);
		bt_read(b,node);	/* Now delete successor */
		i = 0;
	}

	/*
	 * Delete item i from leaf node "node"
	 */
	BB->b_nitems--;
	for (; i < BB->b_nitems; i++)	/* shuffle down */
		strassgn(BB->b_i[i],BB->b_i[i+1]);
	bt_write(b,node);
	/*
	 * If necessary, readjust key values to keep branching factor high
	 */
	while (BB->b_nitems < BT_M/2 && node != b->b_h.b_root) {
		register lr;		/* left or right sibling */
		register parpos;	/* position if parent */
		register b_ndx sibling;

		/* Shorthand */
		sibling = b->b_sibling[b->b_level];
		lr = b->b_lr[b->b_level];
		parent = b->b_path[b->b_level-1];
		parpos = b->b_ptr[b->b_level-1];
		if (lr == BT_LEFT)
			parpos--;
#ifdef DEBUG
   printf("redistribute %s sibling %d with parent %d[%d] and node %d\n",
	lr==BT_LEFT?"left":"right",sibling,parent,parpos,node);
#endif

		bt_read(b,sibling);

		if (BB->b_nitems == BT_M/2) {
			register extra;
			/*
			 * sibling has == BT_M/2 items, in which case
			 * merge node and parent[parpos] and sibling
			 * together into one, then delete parent[parpos]
			 */
			extra = bt_merge(b,node,lr);
#ifdef	DEBUG
printf("Merge node %d with sibling %d and parent %d[%d], return %d\n",
	node,sibling,parent,parpos,extra);
#endif
			/*
			 * extra is the number of the free slot left
			 * by bt_merge because of extra child.
			 */
			bt_write(b,node);	/* caching should keep this */
			bt_free(b,sibling);
			bt_read(b,parent);
			/*
			 * remove item from parent
			 */
			strassgn(item,BB->b_i[parpos]);
			BB->b_nitems--;
			for (i=parpos; i < BB->b_nitems; i++)
				strassgn(BB->b_i[i],BB->b_i[i+1]);
			if (lr == BT_LEFT)	/* adjust child pointer */
				BB->b_i[parpos-1].b_child = node;

			bt_write(b,parent);

			bt_read(b,node);	/* cached */
			/*
			 * bt_merge left extra child ptr in
			 * BB->b_i[extra].b_child
			 */
			item.b_child = BB->b_i[extra].b_child;
			strassgn(BB->b_i[extra],item);
			bt_write(b,node);
			/*
			 * We have deleted from parent. Check that it hasn't
			 * underflowed
			 */
			node = parent;
			bt_read(b,node);	/* cached */
			b->b_level--;
		} else {
			register b_ndx ch;
			struct btreei item1;
			/*
			 * sibling has > BT_M/2 items, so get one from there
			 */
			if (lr == BT_RIGHT) {	/* a right sibling */

				strassgn(item,BB->b_i[0]);
				ch = BB->b_ch0;

				/* update sibling */

				BB->b_ch0 = BB->b_i[0].b_child;
				BB->b_nitems--;
				for (i=0; i < BB->b_nitems; i++)
					strassgn(BB->b_i[i],BB->b_i[i+1]);
				bt_write(b,sibling);

				/* update parent */

				bt_read(b,parent);
				strassgn(item1,BB->b_i[parpos]);
				item.b_child = sibling;
				strassgn(BB->b_i[parpos],item);
				bt_write(b,parent);

				/* update original node */

				bt_read(b,node);
				item1.b_child = ch;
				strassgn(BB->b_i[BB->b_nitems],item1);
				BB->b_nitems++;

				bt_write(b,node);

				return 1;
			} else {	/* a left sibling */

				/* update sibling */
				strassgn(item,BB->b_i[--BB->b_nitems]);
				ch = item.b_child;
				bt_write(b,sibling);

				/* update parent */

				bt_read(b,parent);
				strassgn(item1,BB->b_i[parpos]);
				item.b_child = node;
				strassgn(BB->b_i[parpos],item);
				bt_write(b,parent);

				/* update original node */

				bt_read(b,node);
				/* insert item1 at 0 */
				for (i=BB->b_nitems-1; i >= 0; i--)
					strassgn(BB->b_i[i+1],BB->b_i[i]);
				BB->b_nitems++;
				item1.b_child = BB->b_ch0;
				BB->b_ch0 = ch;
				strassgn(BB->b_i[0],item1);

				bt_write(b,node);

				return 1;
			}
		}
	}
	if (BB->b_nitems == 0)	/* root became empty */
		if (b->b_h.b_depth > 1) {	/* and tree isn't empty so */
			register b_ndx r = BB->b_ch0;

			b->b_h.b_depth--;		/* change root */
			bt_free(b,b->b_h.b_root);
			b->b_h.b_root = r;
			b->b_hchd++;
		} else
			bt_write(b,node);
	return 1;
}

/*
 * Free a block of file storage
 */
bt_free(b,bn)
register BTREE	*b;
b_ndx	bn;
{
#ifdef	DEBUG
printf("bt_free: free %u to list %u\n",bn,b->b_h.b_free);
#endif
	void lseek(b->b_fd,(long)BTBSIZ*(long)bn,0);
	void write(b->b_fd,(char *)&b->b_h.b_free,sizeof(b_ndx));
	b->b_h.b_free = bn;
	b->b_hchd = 1;
}

/*
 * Merge the block "node" into the one currently in memory, before
 * (lr==BT_RIGHT) or after (lr==BT_LEFT) the existing entries.
 * Lleave the extra child attached to a keyless item between the two,
 * and return the index of this item.
 *
 * This could be improved by using the spare buffer.
 */
bt_merge(b,node,lr)
register BTREE	*b;
register b_ndx	node;
int	lr;
{
	register i;
	register k;
	register extra;
	short	nitems = -1;
	b_ndx ch0;

	void lseek(b->b_fd,(long)node*(long)BTBSIZ,0);
	/* get no. of items */
	/* get b_ch0 for node */
	if (read(b->b_fd,(char *)&nitems,sizeof(nitems)) != sizeof(int)
	 || read(b->b_fd,(char *)&ch0,sizeof(b_ndx)) != sizeof(b_ndx))
		raise(class(ERRNO,errno),b->b_name);
	if (nitems  < 0 || nitems+BB->b_nitems+1 > BT_M)
		raise(E_CORRUPT,b->b_name);

	if (lr == BT_RIGHT) {	/* shuffle up existing items */
		for (i = BB->b_nitems-1; i >= 0; i--)
			strassgn(BB->b_i[i+nitems+1],BB->b_i[i]);
		BB->b_i[extra = nitems].b_child = BB->b_ch0;
		BB->b_ch0 = ch0;
		i = 0;
	} else {
		i = BB->b_nitems;
		BB->b_i[extra = i++].b_child = ch0;
	}
	BB->b_nitems += nitems+1;
#ifdef	DEBUG
printf("Read %d items from node %d with ch0 %d, lr = %d\n",
nitems,node,ch0,lr);
#endif
	for (k = 0; k < nitems; k++)
		if (read(b->b_fd,(char *)&BB->b_i[i++],sizeof(struct btreei))
				!= sizeof(struct btreei))
			raise(class(ERRNO,errno),b->b_name);
	return extra;
}
