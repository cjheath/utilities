/*
 *	Mandelbrot set program for X11
 *
 *	$Id: mandel.h,v 1.3 1996/07/13 13:25:49 cjh Exp $
 */

#define	RANGE	256		/* Largest value in function domain */

#ifndef	HZ
#define	HZ	50
#endif

/*
 * Window information
 */
typedef struct
{
	Window		wid;
	int     	width, height;
	int		mapped;
} WindowT;

/*
 * Image parameters and results
 */
typedef struct
{
	double		real_origin;
	double		imag_origin;
	double		window_delta;
	int		depth;		/* Max number of iterations searched */

	unsigned char*	save;		/* pixmap save buffer */
	long		saved;		/* number of points saved */
	long		savesize;	/* Size of save buffer */
} ComputationT;

int	FillWindow(
		Display*	display,
		unsigned long*	pixel,
		int		npixel,
		WindowT*	w,
		ComputationT*	area_p,
		int		(*ev_handler)()/* Event handler. Returns True to continue */
	);
