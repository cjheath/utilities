#include	<stdio.h>
#include	"bt.h"

bt_stack(b)
register BTREE *b;
{
	register i;

	printf("bt search stack, level %d\n",b->b_level);
	for (i=0; i <= b->b_level; i++)
		printf("%d[%d], %s sibling %d\n",
			b->b_path[i],
			b->b_ptr[i],
			b->b_lr[i] == BT_LEFT?"left":"right",
			b->b_sibling[i]);
}

bt_struct(b,dspla)
register BTREE *b;
int	(*dspla)();
{
	bt_lock(b);
	printf("root %d, depth %d, eof %d, freelink %d\n\n",
		b->b_h.b_root,b->b_h.b_depth, b->b_h.b_next,b->b_h.b_free);
	bt_inorder(b,b->b_h.b_root,0,dspla);
	bt_ulock(b);
}

void
bt_inorder(b,blk,lev,dspla)
register BTREE	*b;
b_ndx	blk;
int	(*dspla)();
{
	register i,j;

	if (blk == 0) {
		tab(lev*8+4);
		printf("No child!\n");
		return;
	}
	bt_read(b,blk);
	tab(lev*8);
	printf("(%d)%d\n",blk,BB->b_nitems);
	for (i = -1; i < BB->b_nitems; i++) {
		if (i >= 0) {
			tab(lev*8+4);
			(*dspla)(BB->b_i[i].b_key);
		}
		if (lev+1 < b->b_h.b_depth) {
			bt_inorder(b,BB->b_i[i].b_child,lev+1,dspla);
			bt_read(b,blk);
		}
	}
}

tab(n)
int n;
{
	register c;

	for (c=0; c <= n-8; c+= 8)
		putchar('\t');
	for (; c < n; c++)
		putchar(' ');
}
