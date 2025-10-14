/*
 *	Sigpause code. Hold off some signals until our terminal writes finish.
 */
#include	<sys/signal.h>

extern	long		sig_oldmask;
extern	int		sig_holding;

#ifndef	sigmask
#define	sigmask(signo)	(1L<<(signo-1))
#endif

inline void
sig_hold()
{
	if (sig_holding++ == 0)
		sig_oldmask = sigblock(
				sigmask(SIGINT)
				| sigmask(SIGQUIT)
				| sigmask(SIGHUP)
				| sigmask(SIGTERM)
				| sigmask(SIGCLD)
#ifdef	SIGTSTP
				| sigmask(SIGTSTP)
#endif	/* SIGTSTP */
			);
}

inline void
sig_unhold()
{
	if (--sig_holding <= 0)
		sigsetmask(sig_oldmask);
}
