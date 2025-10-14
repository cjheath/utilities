/*
 *	Color conversions, HSL to RGB and RGB to HSL
 *
 *	RBGSCALE is 255 for 8 bit rgb, 65535 for 16 bit rgb.
 *	X normally uses 65536.
 *
 *	Author: Clifford Heath, Hewlett Packard Australian Software Operation.
 *	Public Domain.  Rip this off as much as you want,
 *	but don't blame me for anything it does or doesn't do.
 */

#define	RGBSCALE	65535		/* XColor standard */

void	hsl2color(double hue, double sat, double lum, XColor* c);
void	color2hsl(register XColor* c, double* hue, double* sat, double* lum);
