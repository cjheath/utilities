#include	"wot.h"

char	*soundex();
char	wbuf[BTDATSIZ+1];

/*
 *	Compare btree keys i & j, returning <0, ==0, or >0
 *	Passed to Btree routines
 */
btmatch(i,j)
char	*i, *j;
{
	struct btreei	ri, rj;

	char	is[BTDATSIZ+1],js[BTDATSIZ+1];
	char	*ip = is, *jp = js;
	long	k;

	/*
	 *	Copy to ensure alignment
	 */
	copy(&ri, i, sizeof(ri));
	copy(&rj, j, sizeof(rj));

	/*
	 *	Compare data
	 *
	 *	All soundex codes will come first in this index.
	 *	We need to adjust 'find nothing' to skip this stuff -
	 *	perhaps also numeric values ?
	 */
	strncpy(is,ri.b_key,BTDATSIZ);
	strncpy(js,rj.b_key,BTDATSIZ);
	js[BTDATSIZ] = is[BTDATSIZ] = '\0';
	while (*ip && Tolower(*jp) == Tolower(*ip))
		ip++,jp++;

	/*
	 *	Find result of comparison
	 */
	if (
		(k = Tolower(*ip) - Tolower(*jp)) == 0	/* key different */
		&&
		(k = ri.b_type - rj.b_type) == 0	/* type different */
	)
		k = ri.b_link - rj.b_link;		/* Compare by rec num */

	if (k > 0)
		return 1;
	if (k < 0)
		return -1;
	return 0;
}

mkkey(outk,str,fld)
struct btreei *outk;
register char	 *str;
{
	register char *o = outk->b_key;

	while (o < outk->b_key+BTDATSIZ) {
		while (*str == ' ')
			str++;
		if (*str != '\0')
			*o++ = *str++;
		else
			*o++ = '\0';
	}
	outk->b_link = recno;
	outk->b_type = fld;
}

/* Boolean saying whether a field is indexed */
fisndxd(fp)
field	*fp;
{
	return fp->ptr[0] != '\0' && fp->isx != TNONE;
}

/*
 *	Add any keys in indexing mode xtype that can be extracted from data.
 *	Return the number of key values added.
 */
addkeys(xtype,data,fno)
char	*data;
{
	return keyops(1, xtype, data, fno);
}

/*
 *	Delete any keys in indexing mode xtype that can be extracted from data.
 *	Return the number of keys deleted.
 */
remkeys(xtype,data,fno)
char	*data;
{
	return keyops(-1, xtype, data, fno);
}

/*
 *	Return the number of key values in indexing mode xtype
 *	that can be extracted from data.
 */
numkeys(xtype,data)
char	*data;
{
	return keyops(0, xtype, data, 0);
}

/*
 *	Add, delete or count key values in a data field.
 */
static
keyops(op, xtype, data, fno)
char	*data;
{
	register char	*p;
	register count = 0;
	char	*s;		/* Soundex result */

	if (*data == '\0')
		return 0;

	switch (xtype)
	{
	default:
	case TNONE:
		return 0;

	case TSIMPLE:
		return keyop(op, data, fno);

	case TWORD:
		p = data;
		while (p = word(p,MINWORD)) {
			if (keyop(op, wbuf, fno))
				count++;
		}
		return count;

	case TPHON:
		p = data;
		while (p = word(p,MINWORD)) {
			if ((s = soundex(wbuf))
			 && keyop(op, s, fno))
				count++;
		}
		return count;
	}
}

/*
 *	Perform an add/delete or count operation on a key value.
 */
static
keyop(op, data, fno)
char	*data;
{
	struct btreei bi;

	if (op < 0)		/* Delete */
	{
		mkkey(&bi,data,fno);
		if (!bt_find(b,&bi))
			return 0;
		bt_delete(b);
		return 1;
	}
	else if (op > 0)	/* Add */
	{
		mkkey(&bi,data,fno);
		bt_add(b,&bi);	/* If add returns 0, key was already there */
		return 1;
	}
	else
		return 1;	/* Count */
}

char *
word(p,min)
register char	*p;
{
	register char	*q;

again:
	if (*p == '\0')
		return 0;
	q = wbuf;
	while (*p && !isdigit(*p) && !isalpha(*p))
		p++;
	while (isdigit(*p) || isalpha(*p))
		if (q < wbuf+BTDATSIZ)
			*q++ = *p++;
		else
			p++;
	*q = '\0';
	if (q < wbuf+min)
		/* Allow one less character if first only is capitalized */
		if (q < wbuf+min-1 || !isupper(wbuf[0]) || !islower(wbuf[1]))
			goto again;
	return p;
}

match(xtype,val,pat)
char *val,*pat;
{
	register char	*p, *v;
	int	s = MATCHBAD;
	char	buf[BTDATSIZ+1];

	if (*pat == '\0')	/* Must match */
		return 0;
	switch (xtype) {
	case TSIMPLE:	/* The words in pat must match the words in val */
		return smatch(val,pat);
	case TNONE:	/* A word in pat must match the word in val */
		p = pat;
		while (p = word(p,1)) {
			s = smatch(val,wbuf);
			if (s == 0)
				return 0;
		}
		return s;
	case TPHON:
	case TWORD:	/* All words in pat must be in val */
		p = pat;
		while (p = word(p,1)) {
			v = val;
			s = MATCHBAD;
			strcpy(buf,wbuf);
			while (v = word(v,MINWORD)) {
				s = smatch(wbuf,buf);
				if (s == 0)
					break;	/* This word matched */
			}
			if (s)
				return s;
		}
		return 0;
	}
	return MATCHBAD;
}

/*
 *	Match a string with a pattern. Ignore case and space.
 *
 *	Any soundex words in pat require the val word's soundex pattern to match
 *	Soundex patterns commence with the \@ character.
 */
static
smatch(val,pat)
char *val,*pat;
{
	char	sbuf[10];		/* Buffer for soundex pattern */

	if (*pat == '@')
	{
		pat = soundex(pat+1);
		if (pat == (char *)0)
			return MATCHBAD;	/* No soundex for pat */
		strcpy(sbuf, pat);
		pat = sbuf;

		val = soundex(val);
		if (val == (char *)0)
			return MATCHBAD;	/* No soundex for val */
	}

	while (*pat) {
		while (isspace(*pat))
			*pat++;
		while (isspace(*val))
			*val++;
		if (Tolower(*val) != Tolower(*pat))
			break;
		*val++;
		*pat++;
	}
	if (*pat == '\0')
		return 0;
	return Tolower(*pat) > Tolower(*val) ? MATCHLO : MATCHHI;
}

/*
 *	Soundex compression
 *	Returns a pointer to a static area or NULL.
 *	Straight from Knuth, but for removal of padding.
 *	Might be better to use 5 or 6 chars.
 *	Probably should have dipthong table for Ro'dg'ers etc.
 */

#define	NCHAR	4	/* Number of chars to output */

char *
soundex(s)
char	*s;
{
	/*			 "abcdefghijklmnopqrstuvwxyz" */
	static	char	code[] = "01230120022455012623010202";
	static	char	obuf[NCHAR+1];
	char	*out = obuf;
	char	*start = s;
	char	put = 0;

	for (out = s; *s; s++)
	{
		if (*s >= 'A' && *s <= 'Z')
			*s += 'a' - 'A';
		if (*s < 'a' || *s > 'z')
			break;
		if (put == 0)
		{		/* Copy first char */
			*out++ = *s;
			put = code[*s-'a'];
			continue;
		}
		if (code[*s-'a'] != put)
		{		/* Different code. */
			if ((put = code[*s-'a']) == '0')
			{
				put = 1;	/* Won't match anything */
				continue;
			}
			*out++ = code[*s-'a'];
		}
		if (out >= start+NCHAR)
			break;
	}
	if (put == 0)
		return (char *)0;

	/*
	while (out < start+NCHAR)
		*out++ = '0';
	 */
	*out = '\0';

	return start;
}
