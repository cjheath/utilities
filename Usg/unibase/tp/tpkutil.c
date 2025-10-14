/*
 *	Key value compare for btree entries
 */
#define	EXTERN	extern
#include	"unibase.h"
#include	"tp.h"

tp_kcmp(k,l)
register Key	*k, *l;
{
	register long r;
	long	kl, ll;

	r = k->k_domain - l->k_domain;
	if (!r)
		r = k->k_attr - l->k_attr;
	if (!r) switch(k->k_domain & ~(TPUNIQUE|TPREVERSE)) {
	case TPSTRING:		/* Bytewise compare */
		r = cmp(k->k_data,l->k_data,TPKDSIZ);
		break;
	case TPLONG:		/* Long int compare */
		copy(&kl,k->k_data,sizeof(kl));
		copy(&ll,l->k_data,sizeof(ll));
		r = kl - ll;
		break;
	default:
		break;
	}
	if (!r && k->k_domain&TPUNIQUE)
		r = k->k_link - l->k_link;
	if (!r)
		return 0;
	if (k->k_domain&TPREVERSE)	/* Reverse order */
		r = -r;
	if (r < 0)
		return -1;
	return 1;
}

/*
 *	Build a key value.
 */
tp_makekey(k,data,size,attr,l,domain)
Key	*k;
var	*data;
link	l;
tiny	domain;
{
	register s;

	s = TPKDSIZ;
	if (size > TPKDSIZ)
		s = size;
	copy(k->k_data,data,s);
	while (s < TPKDSIZ)
		k->k_data[s++] = 0;
	k->k_attr = attr;
	k->k_domain = domain;
	k->k_link = l;
}
