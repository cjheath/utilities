Status 		XCreateHSLColormap(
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
		);
