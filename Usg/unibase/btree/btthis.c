#include	"bt.h"

/*
 * Return the current item.
 */
bt_this(b,key)
register BTREE *b;
var	*key;
{
	var	*v, *e = key + BTKSIZ;

	bt_chp(b);	/* Check pointer */
	if (!b->b_lockd)
		raise(E_NLOCK,b->b_name);
	if (!bt_adjust(b))
		return 0;
	v = BB->b_i[b->b_ptr[b->b_level]].b_key;
	while (key < e)
		*key++ = *v++;
	return BTKSIZ;
}

/*
 * Adjust the stack so that it points to a real item,
 * not just to the place to insert one.
 */
bt_adjust(b)
BTREE	*b;
{
	while (b->b_level >= 0) {
		if (b->b_ptr[b->b_level] < 0) { /* May occur after a bt_prev */
			if (--b->b_level < 0)
				break;
			b->b_ptr[b->b_level]-- ;
			continue;
		}
		bt_read(b,b->b_path[b->b_level]);
		if (b->b_ptr[b->b_level] >= BB->b_nitems)
			b->b_level--;
		else	break;
	}
	return b->b_level >= 0;
}
