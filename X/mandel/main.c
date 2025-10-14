/*
 *	Mandelbrot set program for X11
 *
 *	$Id: main.c,v 1.11 1996/07/13 13:25:49 cjh Exp $
 */
#include	<stdio.h>
#include	<stdlib.h>
#include	<memory.h>
#include	<sys/types.h>
#include	<sys/stat.h>
#include	<X11/Xos.h>
#include	<X11/Xlib.h>
#include	<X11/Xutil.h>
#include	<X11/cursorfont.h>

#include	<log2.h>
#include	<mandel.h>
#include	<hslmap.h>

#define	max(a, b)	((a) > (b) ? (a) : (b))

char*	 	cmd;

/*
 * X globals
 */
Display*	display;
int		screen;
Cursor		heart_cursor;	/* To display when done */

/*
 * Colour map information
 */
int		cmapcells;
Colormap	cmap;
unsigned long	pixel[RANGE];	/* Pixel for each value in function range */
int		npixel;		/* Number of pixels in use */

WindowT		window;

ComputationT	area;

/*
 * Computation state
 */
typedef enum
{
	StateNotYetExposed,	/* Window isn't yet showing */
	StateDone,		/* All points computed */
	StateStopped,		/* Marker, before this we're not updating */
	StateRestoring,		/* Restoring saved data */
	StateComputing,		/* Computing new points */
	StateRefining		/* Deepening existing search, not in use */
} ComputationStateT;

ComputationStateT	state;

/*
 * Prototypes
 */
void		FatalError(char* identifier);
void		CreateMainWindow(char* name, char* geom, int argc, char** argv);
void		CreateCursors();
int		HandleEvent(XEvent* event);
void		Save();
int		Restore(char* filename);
int		TrackMouse(int originx, int originy);

int
main(int argc, char** argv)
{
	int	i;
	char*	dispname = getenv("DISPLAY");
	char*	geom = 0;
	char*	restore = 0;
	int	HandleEvent();
	int	wasstopped;
	int	planes;

	if ((cmd = strrchr(argv[0], '/')) != 0)
		cmd++;
	else
		cmd = argv[0];

	/* Options */
	for (i = 1; i < argc; i++)
	{
		char    *cp;

		if (!strncmp(argv[i], "-g", 2))
		{		/* geometry */
			i++;
			geom = argv[i];
			continue;
		}

		if (!strncmp(argv[i], "-d", 2))
		{		/* display */
			i++;
			dispname = argv[i];
			continue;
		}

		if (!strncmp(argv[i], "-r", 2))
		{		/* restore */
			i++;
			restore = argv[i];
			continue;
		}

		cp = strchr(argv[i], ':');	/* old-style display */
		if (cp != NULL)
		{
			dispname = argv[i];
			continue;
		}

		printf("Usage: %s filename [ -geometry geom] [ [-display] display]\n", cmd);
		exit(EXIT_FAILURE);
	}

	/* Open up the display. */

	if ((display = XOpenDisplay(dispname)) == NULL)
		FatalError("can't open display");

	screen = DefaultScreen(display);
	planes = DisplayPlanes(display, screen);
	cmapcells = DisplayCells(display, screen);

	if (planes <= 8)
		npixel = cmapcells-16;
	else
		npixel = 256;
	i = XCreateHSLColormap(
			display, screen,
			&cmap, pixel,
			&npixel,
#if 0				/* Once through the spectrum */
			0.0, 1.0, 1.0,
			1.0, 1.0, 1.0
#elif 0				/* Six times through the spectrum, dimming */
			0.0, 1.0, 1.0,
			6.0, 0.6, 0.6
#else				/* Three times through the spectrum, brightening */
			0.0, 1.0, 0.6,
			3.0, 1.0, 1.0
#endif
		);
	if (i == Success)
	{
		if (cmap)
			XInstallColormap(display, cmap);
	}
	else
		printf("%s: couldn't create colormap, %d.\n", cmd, i);

	CreateMainWindow(cmd, geom, argc, argv);

	CreateCursors();

	XSelectInput(
		display,
		window.wid,
		ExposureMask
		|KeyPressMask
		|StructureNotifyMask
		|ButtonPressMask
	);
	XMapWindow(display, window.wid);

	/* Await initial events to avoid redisplay */
	state = StateNotYetExposed;

	if (!restore			/* If we don't want to restore */
	 || !Restore(restore))		/* or can't, then... */
	{
		/*
		 * Do entire Mandelbrot
		 */
		area.window_delta = 3.0;
		area.real_origin = -2.0;
		area.imag_origin = -1.5;

		/*
		 * Initialize for saving data points.
		 */
		area.save = malloc((unsigned)(area.savesize = 1024));
		area.saved = 0;
	}

	/*
	 * Main loop.
	 */
	wasstopped = state <= StateStopped;
	for (;;)
	{
		XEvent	event;

		if (state <= StateStopped)
		{
			if (!wasstopped)
				XDefineCursor(display, window.wid, heart_cursor);
			wasstopped = True;

			XNextEvent(display, &event);
			HandleEvent(&event);
		}
		else
		{
			if (wasstopped)
				XUndefineCursor(display, window.wid);
			wasstopped = False;

			if (FillWindow(
					display,
					pixel, npixel,
					&window,
					&area,
					HandleEvent
				)
			)
				state = StateDone;
		}
	}
}

void
FatalError(char* identifier)
{
	fprintf(stderr, "%s: %s\n", cmd, identifier);
	exit(-1);
}

void
CreateMainWindow(char* name, char* geom, int argc, char** argv)
{
	XSetWindowAttributes	xswa;
	unsigned int		xswa_mask;
	XSizeHints		hints;
	int			i, x, y, w, h;
	XWindowAttributes	root_att;
	Window			rootW = RootWindow(display, screen);

	XGetWindowAttributes(display, rootW, &root_att);

	/*
	 * Arrange the geometry.
	 * Choose default window size
	 */
	window.width = window.height = pow2(log2(root_att.height)-1);
	x = y = w = h = 1;
	i = XParseGeometry(geom, &x, &y, &w, &h);
	if (i & WidthValue)
		window.width = w;
	if (i & HeightValue)
		window.height = h;
	if (i & XValue || i & YValue)
		hints.flags = USPosition;
	else
		hints.flags = PPosition;

	hints.flags |= USSize;

	if (i & XValue && i & XNegative)
		x = XDisplayWidth(display, screen)-window.width-abs(x);
	if (i & YValue && i & YNegative)
		y = XDisplayHeight(display, screen)-window.height-abs(y);

	xswa_mask = CWBackPixel;	/* Set background pixel */
	xswa.background_pixel = 1;	/* White */
	if (cmap)
	{
		xswa_mask |= CWColormap;
		xswa.colormap = cmap;
	}
	xswa_mask |= CWBitGravity;
	xswa.bit_gravity = NorthWestGravity;
	/*
	xswa_mask |= CWBackingStore;
	xswa.backing_store = Always;
	*/

	/*
	 * Create the window
	 */
	window.wid = XCreateWindow(
			display, rootW,
			x, y,
			window.width, window.height,
			2,
			0,
			CopyFromParent,
			CopyFromParent,
			xswa_mask,	/* SetWindowAttributes mask */
			&xswa
		);

	if (!window.wid)
		FatalError("Can't open main window");

	/*
	 * Set the window manager hints.
	 */
	hints.x = x;
	hints.y = y;
	hints.width = window.width;
	hints.height = window.height;
	hints.max_width = DisplayWidth(display, screen);
	hints.max_height = DisplayHeight(display, screen);
	hints.min_width = 32;
	hints.min_height = 32;
	hints.width_inc = hints.height_inc = 32;

	hints.min_aspect.x =
	hints.min_aspect.y =
	hints.max_aspect.x =
	hints.max_aspect.y = 1;		/* Lock the window square */

	hints.flags |= PMaxSize | PMinSize | PResizeInc | PAspect;

	XSetStandardProperties(
			display,
			window.wid,
			name,		/* Window name */
			name,		/* Icon name */
			None,		/* Icon Pixmap */
			argv,		/* Arguments */
			argc,
			&hints
		);
}

void
CreateCursors()
{
	/*
	Cursor		lowerleft_cursor, upperleft_cursor,
			lowerright_cursor, upperright_cursor;

	lowerleft_cursor = XCreateFontCursor(display, XC_ll_angle);
	upperleft_cursor = XCreateFontCursor(display, XC_ur_angle);
	lowerright_cursor = XCreateFontCursor(display, XC_lr_angle);
	upperright_cursor = XCreateFontCursor(display, XC_ur_angle);
	*/
	heart_cursor = XCreateFontCursor(display, XC_heart);
}

/*
 *	Handle events.
 *		Exit when the Q or q key is pressed,
 *		Return False if new coordinates were selected,
 *		Return True otherwise.
 */
int
HandleEvent(XEvent* event)
{
	XButtonEvent*	but_event;
	XKeyEvent*	key_event;
	KeySym		ks;
	XComposeStatus	status;
	char		tmpstr[128];
	XExposeEvent*	expE;
	XConfigureEvent* confE;
	int		log2ws, log2newws;

	switch (event->type)
	{
	case ButtonPress: 
		but_event = (XButtonEvent *) event;

		if (but_event->window == window.wid)
		{
			switch (but_event->button)
			{
			case Button1:
#if 0
				if (saved > 16384)
					Save();	/* We worked hard for that */
#endif

				/*
				 * If we get a new rectangle, zoom in.
				 */
				return TrackMouse(but_event->x, but_event->y);

			default:
				break;
			}
		}
		else
			break;	/* Huh? what window is it then? */
		break;

	case KeyPress: 
		key_event = (XKeyEvent *) event;
		XLookupString(key_event, tmpstr, 128, &ks, &status);
		switch (tmpstr[0])
		{
		case 'q':		/* Quit */
		case 'Q':
#if 0
			if (saved > 16384)
				Save();	/* We worked hard for that */
#endif
			exit(0);

		case 'h':		/* Halve the window coordinates */
		case 'H':
			if (pow2rnd(window.width) == window.width)
				XResizeWindow(display, window.wid, window.width/2, window.width/2);
			else if (pow2rnd(window.height) == window.height)
				XResizeWindow(display, window.wid, window.height/2, window.height/2);
			else
				XResizeWindow(
					display,
					window.wid,
					pow2rnd(window.width/2),
					pow2rnd(window.width/2)
				);
			return False;	/* restore from saved */

		case 'd':		/* Double the window coordinates */
		case 'D':
			if (pow2rnd(window.width) == window.width)
				XResizeWindow(display, window.wid, window.width*2, window.width*2);
			else if (pow2rnd(window.height) == window.height)
				XResizeWindow(display, window.wid, window.height*2, window.height*2);
			else
				XResizeWindow(
					display,
					window.wid,
					pow2rnd(window.width),
					pow2rnd(window.width)
				);
			state = StateNotYetExposed; /* Wait for the event */
			break;

		case 's':		/* Save */
		case 'S':
			Save();
			break;
		}
		break;

	case Expose: 
		expE = (XExposeEvent *) event;

		/*
		 * I ought to do better than this!
		 * Maybe I should just turn on backing store....
		 * filling rectangles is so slow.
		 */
		if (expE->count == 0)
		{
			state = StateRestoring;
			return False;	/* restore from saved */
		}
		break;

	case UnmapNotify: 
		window.mapped = False;
		return False;	/* So that Compute knows it's unmapped */

	case MapNotify: 
		window.mapped = True;
		break;

	case ConfigureNotify: 
		confE = (XConfigureEvent *) event;
		if (window.width == confE->width && window.height == confE->height)
			return True;	/* No size change */

		/*
		 * Resized - find out if window_delta will change.
		 */
		log2ws = log2(max(window.width, window.height));
		log2newws = log2(max(confE->width, confE->height));

		window.width = confE->width;
		window.height = confE->height;

		/*
		printf("reconfigure to %dx%d\n", window.width, window.height);
		 */

		if (log2newws != log2ws)
		{
			printf(
				"Changing size from %d to %d\n",
				01<<log2ws,
				01<<log2newws
			);

			/*
			 * The window resize affected us.
			 * Start again at a different magnification.
			 */
			return False;
		}
		else
			return True;	/* Continue */

	case CirculateNotify: 
	case DestroyNotify: 
	case GravityNotify: 
	case ReparentNotify: 
		break;

	default: 
		printf("event type=%ld\n", (long)event->type);
		FatalError("Unexpected X_Event");
		break;
	}			/* end of switch */
	return state > StateStopped;	/* True = not stopped, can continue */
}

void
Save()
{
	char		filename[256];
	int		fd;
	extern int	errno;

	if (area.savesize == 0)
		return;	/* Not saving */

	sprintf(
		filename,
		"%g_%g_%g",
		area.real_origin,
		area.imag_origin,
		area.window_delta
	);

	if ((fd = creat(filename, 0666)) < 0
	 || write(fd, &area.real_origin, sizeof(double)) != sizeof(double)
	 || write(fd, &area.imag_origin, sizeof(double)) != sizeof(double)
	 || write(fd, &area.window_delta, sizeof(double)) != sizeof(double)
	 || write(fd, area.save, area.saved) != area.saved)
		perror(filename);
	else
		close(fd);
}

int
Restore(char* filename)
{
	int		fd;
	struct	stat	sb;

	if ((fd = open(filename, 0)) < 0
	 || fstat(fd, &sb) < 0
	 || sb.st_size < 3*sizeof(double)
	 || read(fd, &area.real_origin, sizeof(double)) != sizeof(double)
	 || read(fd, &area.imag_origin, sizeof(double)) != sizeof(double)
	 || read(fd, &area.window_delta, sizeof(double)) != sizeof(double))
	{
		perror(filename);
		close(fd);
		return False;
	}

	if (area.real_origin < -2.0 || area.real_origin > 1.0
	 || area.imag_origin < -1.5 || area.imag_origin > 1.5
	 || area.window_delta > 3.0 || area.window_delta <= 0)
	{
		fprintf(stderr, "%s doesn't appear to be a save file\n", filename);
		close(fd);
		return False;
	}

	if (area.save)
		free(area.save);
	area.saved = area.savesize = 0;

	if (sb.st_size > 3*sizeof(double))
	{
		area.saved = sb.st_size-3*sizeof(double);
		if ((area.save = (unsigned char*)malloc(area.saved)) == 0)
		{
			fprintf(stderr, "%s: no memory to restore\n", filename);
			area.saved = 0;
			close(fd);
			return False;
		}

		area.savesize = area.saved;
		if (read(fd, area.save, area.saved) != area.saved)
		{
			perror(filename);
			area.saved = 0;
		}

		close(fd);
	}
	state = StateRestoring;
	return True;
}

/*
 *	called when there's a button press in the window.
 *	draws the pixel value, and loops until button is released
 */
int
TrackMouse(int originx, int originy)	/* Starting mouse coordinates */
{
	Window		rootWtrash, childWtrash;
	int		rx, ry;		/* Root window coordinates, not used */
	int		x, y;		/* Mouse coordinates */
	int		sizex, sizey;	/* Size of square */
	int		lastx, lasty;	/* Last mouse coordinates */
	unsigned int	mask;
	GC		xor_gc;
	unsigned long	gcmask;
	XGCValues	gcval;
	int		hadrect = False;
	int		compute_wsize;

	/*
	 * Create a copy of the default GC and change it to XOR.
	 */
	xor_gc = XCreateGC(display, window.wid, (unsigned long)0, &gcval);
	XCopyGC(
		display,
		DefaultGC(display, screen),
		(unsigned long)0x3FFFFF,	/* Maybe ~0L would work... */
		xor_gc
	);
	gcval.function = GXinvert;
	gcmask = GCFunction;
	XChangeGC(display, xor_gc, gcmask, &gcval);

	lastx = lasty = 0;	/* Shut lint up */
	sizex = sizey = 0;	/* Shut lint up */
	for (;; lastx = x, lasty = y)
	{
		if (!XQueryPointer(
				display,
				window.wid,
				&rootWtrash,
				&childWtrash,
				&rx,
				&ry,
				&x,
				&y,
				&mask
			)
		)
			break;

		if (!(mask & Button1Mask))
			break;		/* button released */

		/*
		 * Undraw previous rectangle.
		 */
		if (hadrect)
			XDrawRectangle(
				display,
				window.wid,
				xor_gc,
				originx, originy,
				sizex, sizey
			);

		if (mask & (Button2Mask|Button3Mask|ShiftMask|ControlMask))
		{
			/*
			 * Move the square if button 2 or 3 down as well
			 */
			originx += x-lastx;
			originy += y-lasty;
			if (hadrect)
				XDrawRectangle(
						display,
						window.wid,
						xor_gc,
						originx, originy,
						sizex, sizey
					);
			continue;
		}

		hadrect = (abs(originx-x) + abs(originy-y)) > 8;
		if (hadrect)
		{
			/*
			 * Only draw a rectangle if x+y > 8
			 *
			 * Normalise the rectangle to a square
			 * using the larger of the two sides.
			 */
			sizey = y-originy;
			sizex = x-originx;
			if (abs(originx-x) > abs(originy-y))
				sizey = y > originy
					? abs(originx-x)
					: -abs(originx-x);
			else
				sizex = x > originx
					? abs(originy-y)
					: -abs(originy-y);

			XDrawRectangle(
				display,
				window.wid,
				xor_gc,
				originx, originy,
				sizex, sizey
			);
		}
	}

	if (!hadrect)
		return True;	/* Continue */

	if (sizex < 0)
	{
		originx += sizex;
		sizex = -sizex;
	}

	if (sizey < 0)
	{
		originy += sizey;
		sizey = -sizey;
	}

	XDrawRectangle(
		display,
		window.wid,
		xor_gc,
		originx, originy,
		sizex, sizey
	);
	XFreeGC(display, xor_gc);

	area.saved = 0;			/* Don't use saved data */
	state = StateComputing;		/* New computation to start */

	compute_wsize = pow2rnd(max(window.width, window.height));
	area.real_origin += area.window_delta/compute_wsize*originx;
	area.imag_origin += area.window_delta/compute_wsize*originy;

	area.window_delta *= (double)sizex/compute_wsize;

	printf(
		"zoom to %.14e+%.14ei delta %.14e\n", 
		area.real_origin,
		area.imag_origin,
		area.window_delta
	);
	return False;	/* Zoom */
}
