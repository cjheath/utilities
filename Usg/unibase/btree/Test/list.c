#include "btuser.h"

main()
{
	register BTREE	*b;
	struct	btreei	bi;

	b = bt_open("btree",btcmp);
	bt_lock(b);
	for(;;) {
		bt_next(b);
		if(!bt_this(b,&bi))
			break;
		printf("%.*s\n",BTKSIZ,bi.b_key);
	}
	bt_close(b);
	exit(0);
}
#include	"util.c"
