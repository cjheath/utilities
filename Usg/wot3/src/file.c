#include	"wot.h"

int	haverec;		/* True when we have data in rec */
link	recno;			/* Link of record we are operating on */
char	*rec;			/* Unpacked record */
char	*vrec;			/* Packed record */
BTREE	*b;			/* The index structure */
VFILE	*datav;			/* The data file */
char	*reason;		/* The reason something failed */

static	unsigned vrsize;	/* Size of current packed record if valid */
static	locked = 0;
static	saved;

long	lseek();
unsigned packrecord();

readrecord(r)
link	r;
{
	register char *p;
	register field	*fp;

	vrsize = vl_read(datav,recno = r,vrec,VRECSIZ);
	if (!vrsize)	/* "can't happen" */
		return 0;
	/* Clear current indexing info */
	for (fp = f; fp < f + NFIELD; fp++) {
		fp->isx = TNONE;
#ifndef	LOCKING
		fp->wasx = TNONE;
#endif
	}
	/* And reset it from the record we read in */
	p = vrec;
	while (*p != '\0') {		/* NB this implies only 63 fields */
		fp = f+((*p>>2)&0x3F);
		fp->isx = (*p&03);
#ifndef	LOCKING
		fp->wasx = (*p&03);
#endif
		p++;
	}
	/* Unpack the record, counting indexed fields */
	for (p++, fp = f; fp < f + NFIELD; fp++, p += strlen(p)+1)
		strncpy(fp->ptr,p,fp->sz);
	return 1;
}

freer()
{
	register field	*fp;

	haverec = 0;
	if (!recno)
		return;
	for (fp = f; fp < f + NFIELD; fp++)
		fp->ptr[0] = '\0';
	updrec();
	recno = 0;
}

addrecord()
{
	recno = 0L;
	vrsize = 0;
	return updrec();
}

writerecord()
{
	return updrec();
}

static
updrec()
{
	register field	*fp;
	int	indexed;

#ifdef	LOCKING
	saved = 0;	/* Don't want to save btree posn */
#endif
	flock();
	if (recno) {
#ifdef	LOCKING
		if (!vrsize) {	/* Don't reread if we haven't unlocked */
			register char	*p = vrec;

			vrsize = vl_read(datav,recno,vrec,VRECSIZ);
			while (vrsize && *p != '\0') {
				/*
				 * set the WAS flags for
				 * the record we just read back
				 */
				fp = f+((*p>>2)&0x3F);
				fp->wasx = (*p&03);
				p++;
			}
		}
#endif
		if (indexed = updindex(vrsize))
			vl_write(datav,recno,vrec,packrecord());
		else if (vrsize) {	/* Not indexed */
			vl_trunc(datav,recno);
		noti:	reason = "No key fields specified, record not stored";
			vrsize = 0;
		}
	} else {
		/* New record, preliminary indexed check */
		for (indexed = 0, fp = f; fp < f + NFIELD; fp++)
			if (fisndxd(fp))
				indexed++;
		if (!indexed)		/* not indexed */
			goto noti;
		recno = vl_addrec(datav,vrec,packrecord());
		if (recno == 0L) {
			reason = "Too many records for demonstration version";
			indexed = 0;
		} else
			if (!updindex(0))
			{		/* Failed to update index */
				vl_trunc(datav, recno);
				goto noti;
			}
	}
	fulock();
	return indexed;
}

static unsigned
packrecord()
{
	register char *p,*q;
	register field	*fp;

	p = vrec;
	/* Store info on which fields are indexed */
	for (fp = f; fp < f + NFIELD; fp++) {
		if (fp->isx != TNONE)
			*p++ = ((fp-f)<<2)|fp->isx;
	}
	*p++ = '\0';
	for (fp = f; fp < f + NFIELD; fp++)
	{
		q = fp->ptr+fp->sz-1;
		while (q >= fp->ptr && *q <= ' ')
			*q-- = '\0';

		for (q = fp->ptr; *p++ = *q++;);
	}
	return vrsize = (unsigned)(p - vrec);
}

/*
 *	Update the index entries
 */
static
updindex(dodel)
{
	register field	*fp;
	register char *p = vrec;
	register indexed = 0;

	if (dodel)
	{	/* There is old data to be deleted */
		while (*p++)
			;
		for (fp = f; fp < f + NFIELD; fp++, p += strlen(p)+1) {
			if (fp->isx == fp->wasx && strcmp(p,fp->ptr) == 0)
			{
				/*
				 *	Data and indexing mode unchanged.
				 *	Just count key values already there.
				 */
				indexed += numkeys(fp->isx, fp->ptr, fp->sz);
			}
			else
			{	/* Indexing mode or data has changed .. */
					/* Delete the old keys, if any */
				indexed -= remkeys(fp->wasx,p,fp-f+1,fp->sz);
					/* Add in the new keys, if any */
				indexed+=addkeys(fp->isx,fp->ptr,fp-f+1,fp->sz);
				fp->wasx = fp->isx;
			}
		}
	}
	else
		for (fp = f; fp < f + NFIELD; fp++)
			indexed += addkeys(fp->isx,fp->ptr,fp-f+1,fp->sz);

	return indexed;
}

#ifdef	LOCKING
static	struct	btreei	savkey;
static	(*oldsig)();	/* saved interrupt vector */
#endif

flock()
{
	if (!locked++) {
#ifdef	unix
		/* Let's have no interruptions, please ! */
		oldsig = signal(SIGINT,SIG_IGN);
#endif
		vl_lock(datav);
		bt_lock(b);
#ifdef	LOCKING
		if (saved)	/* Return to where we were in btree */
			bt_find(b,&savkey,BTKSIZ);
#endif
	}
	saved = 0;
}

fulock()
{
	if (!locked)
		raise(E_NLOCK,dbname);
	if (!--locked) {
#ifdef	LOCKING
		if (saved)
			/* save current btree posn */
			saved = bt_this(b,&savkey) != 0 ;
		vrsize = 0;	/* Make sure we re-read the record */
#endif
		bt_ulock(b);
		vl_ulock(datav);
#ifdef	unix
		signal(SIGINT,oldsig);
#endif
	}
}

savulock()
{
	if (!locked)
		return;
	saved = 1;	/* The position will be saved before unlock */
	fulock();
}
