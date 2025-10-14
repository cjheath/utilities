#include	"unibase.h"
#include	"bt.h"

struct	btreei {
	char	b_key[12];
	short	b_junk[2];
	link	b_link;
};

int	bt_cmp();		/* In util.c */
char	*strrchr();
