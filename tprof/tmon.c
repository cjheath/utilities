/*-
 * Copyright (c) 1991 The Regents of the University of California.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This product includes software developed by the University of
 *	California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#if 0
#ifndef lint
static char sccsid[] = "@(#)tmon.c	5.3 (Berkeley) 5/22/91";
#endif /* not lint */
#endif

#include <unistd.h>
#include <stddef.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/time.h>

#ifdef DEBUG
#include <stdio.h>
#endif

#include "tmon.h"

#define	FUNCSTACKDEPTH		1024	/* Maximum function call nesting */
#define	FUNCDENSITY		128	/* Determines hash table chain length */

/*
 * Function call stack
 */
struct	funcstack
{
	struct timeval		starttime;	/* gettimeofday */
	int			start_allocs;	/* memory profile values */
	long			start_mem_alloced;
	long			start_mem_freed;
	long			start_peak;
	void*			retaddr;	/* Return address */
	void*			selfaddr;
	struct funcentry*	funcent;	/* funcentry for results */
};

extern	void		moncontrol(int);
extern	void		monstartup(char*, char*);
extern	void		_mcleanup(void);
extern	void		mcount(void);	/* asm ("mcount"); */
extern	long long	mreturn(void);
extern	void		_mreturn(void);	/* asm ("_mreturn"); */
/* extern */ char *minbrk;		/* asm ("_minbrk"); */
inline	long long	difftimeval(struct timeval, struct timeval);

extern	void		_logmalloc(size_t);
extern	void		_logfree(size_t);
static	void		calcstats(struct funcstack*, struct timeval*);

/*
 * hashtable is an array of unsigned shorts indexing functable
 */
static	int			profiling = 3;	/* Profile when == zero */

static	char*			s_lowpc = 0;	/* Low pc profiled */
static	char*			s_highpc = 0;	/* High pc profiled */
static	unsigned long		s_textsize = 0;	/* pc range */

static	unsigned short*		hashtable;	/* Main hash table */
static	int			hashlimit;	/* ... and size */
static	struct funcentry*	functable = 0;	/* Function table */
static	struct funcentry*	funclimit = 0;	/* ... and end pointer */

static	struct funcstack*	stack;		/* return address stack */
static	struct funcstack*	stacktop;	/* current top of stack */
static	struct funcstack*	stacklimit;	/* top of allocated area */

/*
 * Memory profiler variables
 */
static	long			MemPeak;	/* High-water mark */
static	long			MemAlloced;	/* Bytes alloc'ed */
static	long			MemFreed;	/* Bytes freed */
static	int			NumAllocs;	/* Number of alloc calls */

/*
 * Control profiling
 *	"profiling" is what mcount checks to see if
 *	all the data structures are ready.
 */
void
moncontrol(int mode)
{
	if (mode)
		profiling = 0;
	else
		profiling = 3;
}

/*
 * Start profiling from lowpc to highpc
 */
void
monstartup(char* lowpc, char* highpc)
{
	int		funcsize;
#define	MSG "No space for profiling buffer(s)\n"

	/*
	 * Compute object code range profiled.
	 */
	s_lowpc = lowpc;
	s_highpc = highpc;
	s_textsize = highpc - lowpc;

	/*
	 * Allocate the "hashtable" array, or hashtable base.
	 */
	hashlimit = s_textsize / FUNCDENSITY;
	hashtable = (unsigned short *) sbrk(hashlimit*sizeof(unsigned short));
	if (hashtable == (unsigned short*)-1) {
		write(2, MSG, sizeof(MSG));
		hashtable = 0;
		return;
	}

	/*
	 * Compute size for func array (hashtable nodes) and allocate them.
	 */
	funcsize = s_textsize / FUNCDENSITY;
	if (funcsize < MINARCS)
		funcsize = MINARCS;
	else if (funcsize > 65534)
		funcsize = 65534;

	functable = (struct funcentry*)sbrk(funcsize * sizeof(struct funcentry));
	if (functable == (struct funcentry*)-1)
	{
		write(2, MSG, sizeof(MSG));
		hashtable = 0;
		functable = 0;
		return;
	}
	funclimit = functable+funcsize;
	functable[0].link = 0;	// First entry contains "next free" counter

	/*
	 * Allocate function return stack
	 */
	stack = (struct funcstack*)sbrk(
			FUNCSTACKDEPTH*sizeof(struct funcstack)
		);
	stacklimit = stack + FUNCSTACKDEPTH;
	stacktop = stack;
	if (stack == (struct funcstack*) -1 ) {
		write( 2 , MSG , sizeof(MSG) );
		hashtable = 0;
		functable = 0;
		stacktop = stack = stacklimit = 0;
		return;
	}

	/*
	 * Remember initial program break for external use
	 */
	minbrk = (char*)sbrk(0);

	moncontrol(1);
}

inline long long
difftimeval(struct timeval tv1, struct timeval tv2)
{
	return (tv1.tv_sec-tv2.tv_sec)*1000000LL + tv1.tv_usec-tv2.tv_usec;
}

void
_mcleanup(void)
{
	int			fd;
	int			hashindex;
	int			fe_index;
	struct timeval		endtime;
	struct tmon_hdr		hdr;

	/*
	 * Stop profiling
	 */
	moncontrol(0);

	gettimeofday(&endtime, (struct timezone*)0);

	/*
	 * If exit gets called inside function, we must accumulate times.
	 */
	while (stacktop-- > stack)
		calcstats(stacktop, &endtime);

	/*
	 * Create output file
	 */
	fd = creat("tmon.out", 0666);
	if (fd < 0)
	{
		perror( "mcount: tmon.out" );
		return;
	}

	memcpy(hdr.magic, TMON_MAGIC, strlen(TMON_MAGIC));

	hdr.total_malloc = MemAlloced;
	hdr.total_free = MemFreed;
	hdr.total_allocs = NumAllocs;
	hdr.peak = MemPeak;
	
	write(fd, &hdr, sizeof(hdr));

	/*
	 * Write all funcentries by passing through the hashtable
	 */
	for (hashindex = 0; hashindex < hashlimit; hashindex++)
	{
		if (hashtable[hashindex] == 0)
			continue;

		for (
			fe_index = hashtable[hashindex];
			fe_index != 0;
			fe_index = functable[fe_index].link
		)
			write(
				fd,
				(char*)&functable[fe_index],
				offsetof(struct funcentry, link)
			);
	}
	close(fd);
}

void
mcount(void)
{
	register unsigned short		*selfpcindex;
	register unsigned short		*frompcindex;
	register struct funcentry	*fe_p;
	register struct funcentry	*prevto_p;
	register long			fe_index;
	register struct funcstack	*fs_p;

	/*
	 *	find the return address for mcount,
	 *	and the return address for mcount's caller.
	 */

	/* selfpcindex = pc pushed by mcount call.
	   This identifies the function that was just entered.  */
	selfpcindex = (void *) __builtin_return_address (0);
	/* frompcindex = pc in preceding frame.
	   This identifies the caller of the function just entered.  */
	frompcindex = (void *) __builtin_return_address (1);

	/*
	 *	check that we are profiling
	 *	and that we aren't recursively invoked.
	 */
	if (profiling) {
		goto out;
	}
	profiling++;

	/*
	 * Hash table is based on selfpcindex - check in range.
	 */
	if ((unsigned long)(((long)selfpcindex - (long)s_lowpc)) > s_textsize)
		goto fail;

	/* Push new stack frame if no overflow */
	if (stacktop < stacklimit)
	{
		void***	ebp;

		fs_p = stacktop++;
		fs_p->selfaddr = selfpcindex;
		fs_p->retaddr = frompcindex;

		asm("movl %%ebp,%0" : "=m" (ebp));	/* Get frame pointer */
		// assert(ebp[0][1] == frompcindex);

		/*
		 * CHANGE OUR CALLER'S RETURN ADDRESS:
		 */
		ebp[0][1] = &_mreturn;	/* arrange that we return via mreturn */
	}
	else
		fs_p = 0;	/* REVISIT: Should write a message here! */

	frompcindex = hashtable + ((long)selfpcindex-(long)s_lowpc)/FUNCDENSITY;
	if (frompcindex >= hashtable+hashlimit)
	{
#define	OVF	"HASHTABLE OVERFLOW\n"
		write(2, OVF, sizeof(OVF));
		exit(1);
	}
	fe_index = *frompcindex;
	if (fe_index == 0) {
		/*
		 * first time called from this func.
		 * Allocate a new funcentry.  The first entry isn't used,
		 * so use its link as the counter to a free slot.
		 */
		fe_index = ++(functable[0].link);
		if (functable+fe_index >= funclimit)
			goto overflow;		/* too many funcs */

		*frompcindex = fe_index;	/* setup pointer to functable */
		fe_p = &functable[fe_index];	/* setup functable */
		fe_p->selfpc = selfpcindex;	/* Actual pc */
		fe_p->count = 1;		/* one call */
		fe_p->totaltime = 0;		/* No time yet! */
		fe_p->childtime = 0;		/* No time yet! */
        	fe_p->self_allocs = 0;
        	fe_p->child_allocs = 0;
        	fe_p->self_mem_alloced = 0;
        	fe_p->child_mem_alloced = 0;
        	fe_p->self_mem_delta = 0;

		fe_p->link = 0;			/* No next funcentry yet */
		goto done;
	}

	/*
	 * Find correct hashtable chain:
	 */
	fe_p = &functable[fe_index];
	if (fe_p->selfpc == selfpcindex) {
		/*
		 * at front of chain; direct hit.
		 */
		fe_p->count++;
		goto done;
	}

	/*
	 * Have to go looking down chain for it.
	 * fe_p points to what we are looking at,
	 * prevto_p points to previous fe_p.
	 * We know it is not at the head of the chain.
	 */
	for (; /* goto done */; )
	{
		if (fe_p->link == 0)
		{
			/*
			 *	fe_p is end of the chain and none of the chain
			 *	had fe_p->selfpc == selfpcindex.
			 *	so we allocate a new funcentry
			 *	and link it to the head of the chain.
			 */
			fe_index = ++(functable[0].link);
			if (functable+fe_index >= funclimit)
				goto overflow;
			fe_p = &functable[fe_index];
			fe_p->selfpc = selfpcindex;	/* Actual pc */
			fe_p->count = 1;		/* one call */
			fe_p->totaltime = 0;		/* No time yet! */
			fe_p->childtime = 0;		/* No time yet! */
			fe_p->self_allocs = 0;
			fe_p->child_allocs = 0;
			fe_p->self_mem_alloced = 0;
			fe_p->child_mem_alloced = 0;
			fe_p->self_mem_delta = 0;
			fe_p->link = *frompcindex;
			*frompcindex = fe_index;
			goto done;
		}

		/*
		 *	otherwise, check the next arc on the chain.
		 */
		prevto_p = fe_p;
		fe_p = &functable[fe_p->link];
		if (fe_p->selfpc == selfpcindex)
		{
			/*
			 * There it is.
			 * Increment its count & move to the head of the chain.
			 */
			fe_p->count++;

			fe_index = prevto_p->link;	/* previous node */
			prevto_p->link = fe_p->link;	/* points to next node*/
			fe_p->link = *frompcindex;	/* we point to first */
			*frompcindex = fe_index;	/* and become first */

			goto done;
		}

	}
done:
	if (fs_p)
	{
		/* Save info into func stack */
		fs_p->funcent = fe_p;
		gettimeofday(&fs_p->starttime, (struct timezone*)0);

		fs_p->start_allocs = NumAllocs;
		fs_p->start_mem_alloced = MemAlloced;
		fs_p->start_mem_freed = MemFreed;
		fs_p->start_peak = MemPeak;
	}
fail:
	profiling--;
	/* and fall through */
out:
	return;		/* normal return restores saved registers */

overflow:
	profiling++; /* halt further profiling */
#   define	TOLIMIT	"mcount: too many functions!\n"
	write(2, TOLIMIT, sizeof(TOLIMIT));
	goto out;
}

static void
calcstats(
	struct funcstack	*sp,
	struct timeval		*endtime
)
{
	struct funcentry*	fe_p;

	int		allocs;
	long		mem_alloced;

	long long		elapsed;
	struct funcstack*	fsp;	/* func stack pointer */

	fe_p = sp->funcent;

	elapsed = difftimeval(*endtime, sp->starttime);

	allocs = NumAllocs - sp->start_allocs;
	mem_alloced = MemAlloced - sp->start_mem_alloced;

	for (fsp = sp - 1; fsp >= stack; --fsp)
		if (fsp->selfaddr == sp->selfaddr)
			break;

	/*
	 * If we have another call of this function further up the stack,
	 * then subtract our time from our child time (because our caller
	 * will add in its self time, which includes us), and do not count
	 * our self time (because the next level copy of the current
	 * function is already counting).
	 * Our children have already added their time to our child_time,
	 * so we just prevent double counting here.
	 */
	if (fsp >= stack)
	{
		fe_p->childtime -= elapsed;
		fe_p->child_allocs -= allocs;
		fe_p->child_mem_alloced -= mem_alloced;
	}
	else
	{
		fe_p->totaltime += elapsed;
		
		fe_p->self_allocs += allocs;
		fe_p->self_mem_alloced += mem_alloced;
		fe_p->self_mem_delta +=
			(mem_alloced - (MemFreed - sp->start_mem_freed));

		if (fe_p->delta_peak < MemPeak - sp->start_peak)
			fe_p->delta_peak = MemPeak - sp->start_peak;
	}

	if (sp > stack)
	{
		sp[-1].funcent->childtime += elapsed;
		sp[-1].funcent->child_allocs += allocs;
		sp[-1].funcent->child_mem_alloced += mem_alloced;
	}
}

long long
mreturn(void)
{
	void**	frame;
	union {
		long long	saved_retval;
		long		words[2];
	} u;
	struct timeval		endtime;

	/*
	 * Save edx before anyone whams it...
	 */
	asm("movl %%ebp,%0" : "=m" (frame));		/* Get frame pointer */
	asm("movl %%edx,%0" : "=m" (u.words[1]));	/* hi word of retval */
	u.words[0] = (long)frame[1]; /* low word of original retval (was eax) */

	/*
	 * Get function end time
	 */
	gettimeofday(&endtime, (struct timezone*)0);

	/* restore real return address */
	stacktop--;
	frame[1] = stacktop->retaddr;

	/*
	 * Record elapsed time as totaltime and as parent's childtime
	 */
	calcstats(stacktop, &endtime);

	/*
	 * Return original return value
	 */
	return u.saved_retval;
}

void
_logmalloc(size_t sz)
{
	++NumAllocs;
	MemAlloced += sz;

	if (MemAlloced - MemFreed > MemPeak)
		MemPeak = MemAlloced - MemFreed;
}

void
_logfree(size_t sz)
{
	MemFreed += sz;
}
