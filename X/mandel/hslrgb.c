/*
 *	Color conversions, HSL to RGB and RGB to HSL
 *
 *	RBGSCALE is 255 for 8 bit rgb, 65535 for 16 bit rgb.
 *
 *	Author: Clifford Heath, Hewlett Packard Australian Software Operation.
 *	Public Domain.  Rip this off as much as you want,
 *	but don't blame me for anything it does or doesn't do.
 */
#include	<X11/Xlib.h>

#define	RGBSCALE	65535		/* XColor standard */

void
hsl2color(double hue, double saturation, double luminance, XColor* c)
{
	double	frac, lx, ly, lz;

	if (saturation < 0)
		saturation = 0;
	if (saturation > 1.0)
		saturation = 1.0;
	if (luminance < 0)
		luminance = 0;
	if (luminance > 1.0)
		luminance = 1.0;

	hue *= 6;
	frac = hue - (int)hue;			/* Fractional part of hue */
	luminance *= RGBSCALE;
	lx = luminance * (1 - saturation);
	ly = luminance * (1 - saturation*frac);
	lz = luminance * (1 - saturation*(1-frac));
	switch ((int)hue % 6)
	{
	case 0: c->red = luminance; c->green = lz; c->blue = lx; break;
	case 1: c->red = ly; c->green = luminance; c->blue = lx; break;
	case 2: c->red = lx; c->green = luminance; c->blue = lz; break;
	case 3: c->red = lx; c->green = ly; c->blue = luminance; break;
	case 4: c->red = lz; c->green = lx; c->blue = luminance; break;
	case 5: c->red = luminance; c->green = lx; c->blue = ly; break;
	}
}

#define	RED	0
#define	GREEN	1
#define	BLUE	2

void
color2hsl(register XColor* c, double* hue, double* saturation, double* luminance)
{
	double		lum_minv, tr, tg, tb;
	unsigned short	minv;
	int		max, min;

	*hue = 0;
	*saturation = 1.0;

	/*
	 *	Work out the maximum and minimum of red, green, blue.
	 */
	if (c->red > c->blue)
	{
		max = RED;
		*luminance = c->red;
		min = BLUE;
		minv = c->blue;
	}
	else
	{
		max = BLUE;
		*luminance = c->blue;
		min = RED;
		minv = c->red;
	}

	if (c->green > *luminance)
	{
		max = GREEN;
		*luminance = c->green;
	}

	if (c->green < minv)
	{
		min = GREEN;
		minv = c->green;
	}

	if (*luminance == 0)
		return;

	lum_minv = *luminance-minv;

	/*
	 *	Saturation is (minimum-maximum)/maximum.
	 */
	if ((*saturation = lum_minv / *luminance) == 0)
	{
		*luminance /= RGBSCALE;		/* Scale the luminance */
		return;
	}

	/*
	 *	Compute hue.
	 */

	tr = (*luminance - c->red) / lum_minv;
	tg = (*luminance - c->green) / lum_minv;
	tb = (*luminance - c->blue) / lum_minv;
	*luminance /= RGBSCALE;		/* Scale the luminance */

	switch (max*3+min)
	{
	case RED*3+RED:		/* Shouldn't happen; saturation == 0 */
	case RED*3+GREEN:	*hue = 5+tb; break;
	case RED*3+BLUE:	*hue = 1-tg; break;

	case GREEN*3+GREEN:	/* Shouldn't happen; saturation == 0 */
	case GREEN*3+RED:	*hue = 3-tb; break;
	case GREEN*3+BLUE:	*hue = 1+tr; break;

	case BLUE*3+BLUE:	/* Shouldn't happen; saturation == 0 */
	case BLUE*3+RED:	*hue = 3+tg; break;
	case BLUE*3+GREEN:	*hue = 5-tr; break;
	}
	*hue /= 6;
}

#ifdef	TEST
#include	<stdio.h>

main()
{
	char	buf[120];
	XColor	c1, c2;
	int	r, g, b;
	double	h, s, l;

	setbuf(stdout, NULL);
	while (printf("r g b ? "), gets(buf))
	{
		if (sscanf(buf, "%d%d%d", &r, &g, &b) != 3)
		{
			printf("huh?\n");
			continue;
		}
		c1.red = r;
		c1.green = g;
		c1.blue = b;
		printf("%d %d %d -> ", c1.red, c1.green, c1.blue);

		color2hsl(&c1, &h, &s, &l);
		printf("%lg %lg %lg -> ", h, s, l);

		hsl2color(h, s, l, &c2);
		printf("%d %d %d\n", c2.red, c2.green, c2.blue);
	}
}
#endif
