/*
 *	Set root window tile to a saved mandelbrot image
 */
#include	<X11/Xos.h>
#include	<X11/Xlib.h>
#include	<X11/Xutil.h>
#include	"adam7.h"

Display*	display;
int		screen, cmapcells;
Window		rootW;
Pixmap		tile;

Adam7State	fs;
char*		cmd;
char*		savefile;
char*		save;

main(argc, argv)
int	argc;
char	**argv;
{
	int		i;
	char		*dispname;
	char		*geom = "64x64";	/* Default geometry */
	int		x, y, w, h;
	int		xpix, ypix, dx, dy;
	int		fd;
	XEvent		event;
	char		*getenv(), *malloc();

	if (cmd = strrchr(argv[0], '/'))
		cmd++;
	else
		cmd = argv[0];

	dispname = getenv("DISPLAY");

	if (argc > 2 && !strncmp(argv[1], "-g", 2))
	{		/* geometry */
		geom = argv[2];
		argc -= 2; argv += 2;
	}

	if (argc < 2)
	{
	usage:	printf("Usage: %s [ -geometry XxY ] savefilename\n", cmd);
		exit(1);
	}

	savefile = argv[1];

	if ((display = XOpenDisplay(dispname)) == NULL)
	{
		printf("Can't open display %s\n", display);
		exit(1);
	}

	i = XParseGeometry(geom, &x, &y, &w, &h);
	if ((i & WidthValue) == 0 || (i & HeightValue) == 0)
		goto usage;
	
	if ((fd = open(savefile, 0)) < 0)
	{
		perror(savefile);
		goto usage;
	}

	i = w*h+3*sizeof(double);
	if ((save = malloc(i)) == 0)
	{
		printf("Out of memory\n");
		exit(1);
	}

	if (read(fd, save, i) < i)
	{
		printf("Insufficient data for tile size\n");
		exit(1);
	}
	save += 3*sizeof(double);
	close(fd);

	screen = DefaultScreen(display);
	rootW = RootWindow(display, screen);
	cmapcells = DisplayCells(display, screen);

	tile = XCreatePixmap(
			display,
			rootW,
			w, h,
			DefaultDepth(display, screen)
		);

	if (w > h)
		adam7_start(&fs, pow2rnd(w));
	else
		adam7_start(&fs, pow2rnd(h));
	while (adam7_next(&fs, &xpix, &ypix))
	{
		if (xpix >= w || ypix >= h)
			continue;	/* Out of the rectangle of interest */

		/*
		 *	Toss points that overflow the edge of the pixmap.
		 */
		if (xpix > w)
			continue;
		if (ypix > h)
			continue;

		image[xpix*w+ypix] = save[fs.count];
	}

	XSetWindowBackgroundPixmap(display, rootW, tile);
	XClearWindow(display, rootW);
	XSync(display, False);
}

/*
 *	Round up x to nearest power of two
 */
long
pow2rnd(x)
long	x;
{
	long	pw2;

	if (x <= 0)
		return 1;
	for (pw2 = 01; pw2 < x; pw2 <<= 1)
		;
	return pw2;
}

/*
 *	Get the log to base 2 of the nearest power of 2 greater than x.
 */
long
log2(x)
long	x;
{
	register int	lg2;
	long		pw2;

	if (x <= 0)
		return 1;
	for (lg2 = 0, pw2 = 01; pw2 < x; pw2 <<= 1, lg2++)
		;
	return lg2;
}
