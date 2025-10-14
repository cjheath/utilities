#include	"bt.h"

/*
 *	move to predecessor
 */
bt_prev(b)
register BTREE	 *b;
{
	bt_chp(b);
	if (!b->b_lockd)
		raise(E_NLOCK,b->b_name);
	if (!bt_adjust(b)) {		/* read root node */
		b->b_level = 0;
		bt_read(b,b->b_path[0] = b->b_h.b_root);
		b->b_ptr[0] = BB->b_nitems;	/* after last item in root */
	}
	if (BB->b_ch0 == 0) {		/* at a leaf */
		b->b_ptr[b->b_level]--;
		void bt_adjust(b);
	} else {
		register subt;
		register b_ndx n;

		subt = b->b_ptr[b->b_level] - 1; /* take left subtree first */
		do {
			bt_sibling(b,subt+1);
			bt_read(b,n = BB->b_i[subt].b_child);
			b->b_path[++b->b_level] = n;
				/* Then take rightmost subtrees */
			subt = b->b_ptr[b->b_level] = BB->b_nitems-1;
		} while (BB->b_ch0 != 0);
	}
}
