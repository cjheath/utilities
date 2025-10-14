/*
 * Create an HSL ramp colormap. (e.g. a spectrum)
 *
 * Try to allocate from the default colormap first, then create a new one.
 *
 * $Id: hslmap.c,v 1.5 1996/07/13 13:25:49 cjh Exp $
 */
#include	<X11/X.h>
#include	<X11/Xos.h>
#include	<X11/Xlib.h>
#include	<X11/Xutil.h>

#include	<stdio.h>
#include	<hslrgb.h>
#include	<hslmap.h>

Status
XCreateHSLColormap(
	Display		*display,
	int		screen,
	Colormap	*cmap,		/* colormap */
	unsigned long	pixel[],	/* The pixel values */
	int         	*count_p,	/* number of colors */
	double		h1,
	double		s1,
	double		l1,	/* starting hue, saturation, luminance */
	double		h2,
	double		s2,
	double		l2	/* ending hue, saturation, luminance */
)
{
	register int	i, j;
	register XColor	*xcolorp;
	XColor		color[256];
	Colormap	dcmap;			/* Default colormap */
	double		hdelta, sdelta, ldelta;
	XVisualInfo	vinfo;
	int		mapsize;
	int		planes;
	int		alloc = *count_p;
	int		red_shift = 0;
	int		green_shift = 0;
	int		blue_shift = 0;

	if (*count_p > 256)		/* eight planes is initial max */
		*count_p = 256;
	planes = DisplayPlanes(display, screen);
	if (*count_p > (01 << planes))	/* Use smaller count if necessary */
		*count_p = 01 << planes;
	if (*count_p < 16)		/* but < 4 really isn't enough! */
	{
		fprintf(stderr, "Bad screen depth %d, can't run, sorry\n", planes);
		return BadValue;
	}
	/*
	fprintf(stderr, "screen depth %d, %d colours\n", planes, *count_p);
	*/

	i = 0;
	xcolorp = color;

	if (XMatchVisualInfo(display, screen, planes, PseudoColor, &vinfo))
	{
		/*
		 * Use a colour map, but maximum eight bit depth!
		 */
		mapsize = vinfo.colormap_size;
		if (mapsize > 256)
			mapsize = 256;

		/*
		 * Try first to allocate the colors out of the default
		 * color map, otherwise create a new one.
		 */
		dcmap = DefaultColormap(display, screen);

		/*
		 * Create a new colormap, allocating all cells
		 */
		*cmap = XCreateColormap(
				display,
				RootWindow(display, screen),
				vinfo.visual,
				AllocAll
			);
		if (!*cmap)
		{
			fprintf(stderr, "XCreateColorMap returned zero\n");
			return BadValue;
		}

		if (*count_p < mapsize)
		{
			/*
			 * Get the current colors for the entries
			 * we don't want to use for our map.
			 */
			while (i < mapsize-*count_p)
			{
				xcolorp->pixel = i++;
				xcolorp++->flags = DoRed|DoGreen|DoBlue;
			}
			XQueryColors(display, dcmap, color, i);
		}
	}
	else if (XMatchVisualInfo(display, screen, planes, TrueColor, &vinfo))
	{
		*cmap = 0;
		for (red_shift = planes; red_shift > 0; red_shift--)
			if (vinfo.red_mask & (01<<red_shift))
				break;
		for (green_shift = planes; green_shift > 0; green_shift--)
			if (vinfo.green_mask & (01<<green_shift))
				break;
		for (blue_shift = planes; blue_shift > 0; blue_shift--)
			if (vinfo.blue_mask & (01<<blue_shift))
				break;
#if 0
		fprintf(
			stderr,
			"truecolor:\n"
			"\tmasks %04lX %04lX %04lX\n"
			"\tshifts %d %d %d\n",
			vinfo.red_mask, vinfo.green_mask, vinfo.blue_mask,
			red_shift, green_shift, blue_shift
		);
#endif
	}
	else
	{
		fprintf(stderr, "Sorry, no matching Visual type\n");
		return BadMatch;
	}

	/*
	 *	Compute deltas.
	 */
	hdelta = (double)(h2-h1) / (*count_p-1);
	sdelta = (double)(s2-s1) / (*count_p-1);
	ldelta = (double)(l2-l1) / (*count_p-1);

	/*
	 *	Compute the color ramp.
	 *
	fprintf(stderr, "colour ramp from entry %d to %d\n", i, alloc-1);
	 */
	j = 0;
	while (i < alloc)
	{
		hsl2color(h1, s1, l1, xcolorp);
		xcolorp->flags = DoRed|DoGreen|DoBlue;
		if (!*cmap)
		{
			pixel[j] = ((xcolorp->red >> (15-red_shift))
						& vinfo.red_mask)
				 | ((xcolorp->green >> (15-green_shift))
						& vinfo.green_mask)
				 | ((xcolorp->blue >> (15-blue_shift))
						& vinfo.blue_mask);
		}
		else
			pixel[j] = xcolorp->pixel = i;
		j++;
		xcolorp++;
		i++;
		h1 += hdelta;
		s1 += sdelta;
		l1 += ldelta;
	}

#if 0
	for (i = 0; i < alloc; i++)
		fprintf(stderr, "\t%s[%d]=#%02x%02X%02X, %04X\n",
			i < mapsize-*count_p ? "def" : "map",
			i,
			color[i].red>>8,
			color[i].green>>8,
			color[i].blue>>8,
			pixel[i]
		);
#endif

	/* Inner pixel is black */
	color[0].pixel = 0;
	pixel[0] = 0;

	if (*cmap)
		XStoreColors(display, *cmap, color, alloc);
	return Success;
}
