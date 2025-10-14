#include	"btest.h"

bt_cmp(i,j)
struct btreei *i,*j;
{
	long	k;

	if (k = strncmp(i->b_key,j->b_key,12))
		goto fail;
	k = i->b_link - j->b_link;
fail:
	if (k > 0)
		return 1;
	if (k < 0)
		return -1;
	return 0;
}
