/*
 *	Display a part of the Mandelbrot set in a window.
 *
 *	$Id: mandel.c,v 1.9 1996/07/13 13:25:49 cjh Exp $
 */
#include	<stdio.h>

#include	<X11/Xos.h>
#include	<X11/Xlib.h>
#include	<X11/Xutil.h>

#include	<mandel.h>
#include	<log2.h>
#include	<adam7.h>

#define	NOT_RESTORING	0		/* Operation modes */
#define	RESTORING	1
#define	DONE_RESTORING	2

long		times();
char*		realloc();
int		Mandel(int limit, double c_real, double c_imag);

int
FillWindow(
	Display*	display,
	unsigned long*	pixel,
	int		npixel,
	WindowT*	w,
	ComputationT*	area_p,
	int		(*ev_handler)()/* Event handler. Returns True to continue */
)
{
	XEvent			event;
	GC			gc;
	Adam7State		fs;
	double			pixel_delta;
	int			edge_len;
	int			xpix, ypix;
	int			dx, dy;
	int			screen;
	long			savesize = area_p->savesize;
	long			time_taken, start_time, trash[4];
	int			restore = NOT_RESTORING;
	unsigned long		lastpix, newpix;
	register unsigned	m = 0;
	register int		checkmask = 0;
	register unsigned char*	save = area_p->save;

	screen = DefaultScreen(display);
	gc = DefaultGC(display, screen);

	XSetBackground(display, gc, lastpix = BlackPixel(display, screen));
	XSetForeground(display, gc, lastpix);

	/*
	 *	Work out the square size for computation.  Choose the
	 *	smallest power of 2 greater than both width and height.
	 */
	if (pow2rnd(w->width) > (edge_len = pow2rnd(w->height)))
		edge_len = pow2rnd(w->width);

	pixel_delta = area_p->window_delta/edge_len;

	start_time = times(trash);

	/*
	 *	Ok, fill it up.
	 */
	adam7_start(&fs, edge_len);
	while (adam7_next(&fs, &xpix, &ypix))
	{
		/*
		 *	Check for events.
		 */
		while (((fs.count & checkmask) == 0) && XPending(display))
		{
			XNextEvent(display, &event);
			time_taken = (times(trash)-start_time)*(1000/HZ);
			if (time_taken > 10000)
				printf(
					"%ld pixels done in %ld ms\n",
					(long)fs.count,
					time_taken
				);
			if ((*ev_handler)(&event) == False)
			{
				/* Event handler said don't continue */
				area_p->save = save;
				area_p->savesize = savesize;
				return False;
			}
		}

		/*
		 *	Check for events each pixel for first 1024,
		 *	then check every 512 pixels.
		 */
		if (fs.count > 1024)
			checkmask = 512-1;

		/*
		 *	Loop handles out of memory condition in save buffer.
		 */
		while (save)
		{
			if (fs.count < area_p->saved)
			{
				if (restore == NOT_RESTORING)
				{
					printf("Restoring from saved data\n");
					restore = RESTORING;
				}
				m = save[fs.count];
				break;
			}
			else
			{
				if (restore == RESTORING)
				{
					printf("Done restoring from saved data\n");
					restore = DONE_RESTORING;
				}

				if (fs.count >= savesize)
				{
					savesize = pow2rnd(fs.count+1);
					save = (unsigned char*)realloc(
							save,
							(unsigned)savesize
						);
					if (!save)
					{
						savesize = 0;
						continue;	/* No memory */
					}
				}

				save[area_p->saved = fs.count] =
				m = Mandel(
					npixel,
					area_p->real_origin + pixel_delta*xpix,
					area_p->imag_origin + pixel_delta*ypix
				);
				break;
			}
		}

		/*
		 *	We're iconised.  Don't bother drawing points.
		 */
		if (!w->mapped)
			continue;

		/*
		 *	Chuck pixels that are off the window.
		 *	N.B. if we are saving we have already
		 *	computed the point.
		 */
		if (xpix >= w->width || ypix >= w->height)
			continue;

		/*
		 *	If we're not saving, compute the point now
		 */
		if (!save)
			m = Mandel(
				npixel,
				area_p->real_origin + pixel_delta*xpix,
				area_p->imag_origin + pixel_delta*ypix
			);

		/*
		 *	Shrink rectangles that overflow the window edge
		 */
		if (xpix+(dx = fs.dx) > w->width)
			dx = w->width-xpix;
		if (ypix+(dy = fs.dy) > w->height)
			dy = w->height-ypix;

		/*
		 *	Set the colour if it's different from previous
		 */
		if (lastpix != (newpix = pixel[(unsigned)m]))
			XSetForeground(display, gc, lastpix = newpix);

		/*
		 *	Fill the rectangle.
		 *	If we're doing individual points (dx=dy=1), a rectangle
		 *	might be an unnecessarily heavy way to do this...
		 */
		XFillRectangle(display, w->wid, gc, xpix, ypix, dx, dy);
	}
	area_p->save = save;
	area_p->savesize = savesize;
	return True;	/* Computation complete */
}

/*
 *	Compute the Mandelbrot function.
 *	return 0 if the complex number (real, imag) is in the Mandelbrot set,
 *	otherwise return the number of iterations required to reach the
 *	point at which it can be known that c is not in the Mandelbrot set.
 */
int
Mandel(int limit, double c_real, double c_imag)
{
	register int	iter;
	double		z_real, z_imag, t_real, t_imag;
	double		r, im;

	z_real = c_real;
	z_imag = c_imag;
	for (iter = 0; iter < limit; iter++)
	{
		/* Compute r + im == Magnitude of z */
		r = z_real*z_real;
		im = z_imag*z_imag;

		if (r+im >= 4)		/* Magnitude too great */
		{
			if (iter == 0)
				iter = 1;
			return iter;	/* c is not in the Mandelbrot set */
		}

		/* t = z*z */
		t_real = r - im;
		t_imag = 2*z_real*z_imag;

		/* z = t + c */
		z_real = t_real+c_real;
		z_imag = t_imag+c_imag;
	}

	return 0;	/* c is in the Mandelbrot set */
}
