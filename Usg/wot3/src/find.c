#include	"wot.h"

struct	btreei	srchkey,foundkey;
struct	btreei	lastkey;
char	srchstr[SEARCHSIZ+1];
char	srchword[SEARCHSIZ+1];
int	mode;
int	found;
int	firstsel;
int	anything;	/* true when we have no search word */
#define	ANYSTART	"A"	/* First key to find when anything search */

findrec()		/* Start a "find" */
{
	register c;
	extern	char	*arg;

	forgetrec();
	if (arg)
	{
		strncpy(srchstr, arg, SEARCHSIZ);
		mvaddstr(FINDY,FINDX,srchstr);
		arg = 0;
	}
	else
	{
		mvaddnstr(FINDY,0,"Search for  ?",SEARCHSIZ+FINDX);
		if (rtext(FINDY,FINDX,SEARCHSIZ,PRINT,srchstr) != K_RETURN)
		{
			mode = FIND;
			endsearch();
			return -1;	/* User hit other than return */
		}
	}
	mvaddnstr(FINDY,0,"Searching for ",FINDX);
	if (*srchstr == '\0')
		mvaddstr(FINDY,FINDX,"anything");
	return startsearch(FIND);
}

/*
 *	Start a "select"
 */
select()
{
	register i;

	forgetrec();
	mvaddnstr(FINDY,0,"Press HOME to search",SEARCHSIZ+FINDX);
	change();
	firstsel = 0;
	for (i = 0; i < NFIELD; i++) {
		if (f[i].ptr[0] != '\0') {
			if (!firstsel)		/* First data */
				firstsel = i+1;
			if (f[i].ptr[0] == '*') {	/* sort on this field */
				firstsel = i+1;
				/* Remove '*' */
				copy(f[i].ptr,f[i].ptr+1,strlen(f[i].ptr));
			}
		}
		strncpy(f[i].sel,f[i].ptr,f[i].sz);
	}
	sfill(FINDY,0,SEARCHSIZ+FINDX,' ');
	if (!firstsel)
		return -1;	/* No data was entered */
	return startsearch(SELECT);
}

startsearch(m)
{
	register n;

	switch(mode = m) {
	case 0:
		return 0;
	case FIND:
		mksrchk(srchstr,0);
		break;
	case SELECT:
		mksrchk(f[firstsel-1].sel,firstsel);
		break;
	}
	flock();
	bt_find(b,&srchkey,BTKSIZ);
	bt_prev(b);
	if (anything)
		srchword[0] = '\0';
	n = nextrec(1);
	fulock();
	return n;
}

endsearch()
{
	register i;

	switch(mode) {
	case SELECT:
		for (i = 0; i < NFIELD; i++)
			f[i].sel[0] = '\0';
		break;
	case FIND:
		sfill(FINDY,0,SEARCHSIZ+FINDX,' ');
		break;
	}
	for (i = 0; i < SEARCHSIZ; srchstr[i++] = '\0')
		;
	found = 0;
	mode = 0;
}

mksrchk(str,fld)
char	*str;
{
	int	had = 0;
	char	*s;

	srchword[0] = '\0';

	/*
	 *	First pass, try not to choose a soundex word.
	 */
	s = str;
	while (s = word(s))
	{
		had = 1;

		if (*wbuf == '@')	/* Soundex pattern */
			continue;	/* Try not to use soundex */
		strcpy(srchword,wbuf);
		break;
	}

	if (srchword[0] == '\0' && had)
	{		/* We had no non-soundex words */
		s = str;
		while (s = word(s))
		{
			if (s = soundex(wbuf+1))
			{
				strcpy(srchword,s);
				break;
			}
		}
	}

	anything = 0;

	if (mode == FIND && srchword[0] == '\0')	/* Find anything */
	{
		strcpy(srchword, ANYSTART);	/* Skip digits and soundex */
		anything = 1;
	}
	mkkey(&srchkey,srchword,fld);
}

nextrec(forw)
{
	char foundv[BTDATSIZ+1];

	flock();
	for (;;) {
		if(forw)
			bt_next(b);
		else
			bt_prev(b);

		foundkey.b_link = -1;
		if (!bt_this(b,&foundkey))
			goto adjust;

		strncpy(foundv,foundkey.b_key,BTDATSIZ);
		foundv[BTDATSIZ]='\0';

		/*
		 * Don't want to find soundex or numbers on anything search
		 */
		if (anything && strcmp(foundv, ANYSTART) < 0)
			goto adjust;	/* So treat it like MATCHLO */

		switch(match(TSIMPLE,foundv,srchword)) {
		case MATCHBAD:
			continue;	/* May be more matches */
		case MATCHHI:
		case MATCHLO:	/* adjust back to last */
	adjust:		if (haverec)
				bt_find(b,&lastkey);
			savulock();
			return 0;	/* No more matches */
		default:
			if (checkrecord(foundkey.b_link)) {
				haverec = 1;
				strassgn(lastkey,foundkey);
				savulock();
				return 1;
			}
			continue;
		}
	}
}

checkrecord(r)
link r;
{
	register field	*d;

	if (mode == FIND) {
		/*
		 * Remove duplicates.
		 * Compare each key field with the searchstring.
		 * If the first match isn't field found,
		 * reject the record.
		 */
		if (!readrecord(r))	/* "Can't happen" */
			return 0;
		for (d = f; d < f+NFIELD; d++) {
			if (d->isx == TNONE || d->ptr[0] == '\0')
				continue; /* Not indexed or no data */
			if (match(d->isx,d->ptr,srchstr) == MATCH) {
				if (foundkey.b_type == d-f+1) {
					found = foundkey.b_type;
					return 1;	/* Pass it */
				} else
					break;		/* Reject */
			}
		}
	} else {	/* mode == SELECT */
		found = 0;
		if (firstsel != foundkey.b_type)
			return 0;
		if (!readrecord(r))	/* "Can't happen" */
			return 0;
		/*
		 * Check that all values in 'sel' match the field values
		 */
		for (d = f; d < f+NFIELD; d++) {
			if (d->sel[0] != '\0' && match(d->isx,d->ptr,d->sel))
				return 0;	/* No match */
		}
		return 1;	/* A match */
	}
	return 0;	/* Try the next one */
}
