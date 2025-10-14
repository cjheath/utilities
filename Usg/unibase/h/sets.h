/*
 *	Set manipulation macros
 */
#ifndef	BPSO
#include	"unibase.h"
#endif

#define	set_def(S,N)	unsigned short S[(N + 2*BPUS -1)/BPUS]
#define	set_in(S,E)	(((S)[(E)/BPUS +1] >> ((E) % BPUS)) & 01)
#define	set_add(S,E)	((set_in(S,E) ? 0 : ++*(S)),\
			(S)[(E)/BPUS +1] |= (1<< ((E)%BPUS)))
#define	set_del(S,E)	((set_in(S,E) ? --*(S) : 0),\
			(S)[(E)/BPUS +1] &= ~(1<< ((E)%BPUS)))
#define	set_cnt(S)	(*(S))
#define	set_siz(S)	(sizeof(S) * BPSO - BPUS)
#define	set_union(S,T,U) _setunion(S,T,U,set_siz(S))
#define	set_inter(S,T,U) _setinter(S,T,U,set_siz(S))
#define	set_zero(S)	_setzero(S,setsiz(S))
#define	set_empty(S)	_setempty(S,setsiz(S))
