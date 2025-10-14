#include	"bt.h"

bt_find(b,key,size)
register BTREE	*b;
struct	btreei	*key;
{
	register s = 0;
	register b_ndx p;
	int item = 0;

	bt_chp(b);
	if (!b->b_lockd)
		raise(E_NLOCK,b->b_name);
	b->b_level = -1;
	p = b->b_h.b_root;
	while (p) {
#ifdef	DEBUG
printf("bt_find: read and search node %u\n",p);
#endif
		bt_sibling(b,item);
		bt_read(b,p);
		b->b_path[++ b->b_level] = p;
		/*
		 * item = index of (first key value >= key)
		 */
		s = bt_search(b,key,&item);
		b->b_ptr[b->b_level] = item;
		if (s) {
#ifdef	DEBUG
printf("found in %u at %d\n",p,item);
#endif
			break;
		}
		/*
		 * Note: This may index the -1th element of BB->b_i.
		 * This is intended, and is the reason why b_ch0 and
		 * b_child are where they are!
		 */
#ifdef	DEBUG
printf("node search failed at %d\n",item);
#endif
		p = BB->b_i[item-1].b_child;
	}
	return s;
}

/*
 * For the current node, remember the nearest sibling of the child at
 * "child" (0 <= child <= BB->b_nitems) and whether it's a left or right
 * one. Nearest is defined as the right one if possible, else the left.
 */
void
bt_sibling(b,child)
register BTREE *b;
{
	register i;
	register l;

	if ((l=b->b_level+1) <= 0)
		return; 	/* root has no siblings */
	if (BB->b_ch0 == 0
	  || child < 0
	  || child > BB->b_nitems)
		raise(E_CORRUPT,"sibling");
	/* set up childs sibling on stack */
	if (child == BB->b_nitems) {
		b->b_lr[l] = BT_LEFT;	/* no right sibling */
		i = child -2;
	} else {
		b->b_lr[l] = BT_RIGHT;
		i = child;
	}
	b->b_sibling[l] = BB->b_i[i].b_child;
}

bt_search(b,key,ptr)
BTREE	*b;
register struct btreei	*key;
int	*ptr;
{
	register cv = 1;
	register nn = BB->b_nitems;
	register i = 0;
	register struct btreei *bi=BB->b_i;
	struct	btreei	nk;

	while (i < nn) {
#ifdef	DEBUG
printf("bt_search: comparing %10.10s with %10.10s\n",bi->b_key,key->b_key);
#endif
		nk = *bi;	/* Structure assign */
		cv = (*b->b_compare)(nk.b_key, key->b_key, BTKSIZ,BTKSIZ);
		bi++;
		if (cv >= 0)
			break;
		else
			i++;
	}
	*ptr = i;
	return cv ? 0: 1;
}
