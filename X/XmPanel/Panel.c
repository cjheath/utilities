/*
 *	Jetstream prototype Motif Panel widget
 *
 *	The Panel widget lays out children in a grid, with constraints that
 *	specify position, stretchability and justification of the children.
 */

#include <stdio.h>
#include <Xm/BulletinBP.h>
#include <Xm/PanelP.h>
#include <Xm/DialogS.h>

/*  Useful macros  */

#define Value(a) (really ? (a)->value : (a)->tempValue)

#define AssignValue(a, v) (really ? (a->value = (v)) : (a->tempValue = (v)))

#define GetPanelConstraint(w) \
    (&((XmPanelConstraintPtr) (w)->core.constraints)->panel)


/* Class functions */

static void    Initialize();
static void    Destroy();
static void    Redisplay();
static void    Resize();
static void    Realize();
static Boolean SetValues();
static void SetValuesAlmost();

static XtGeometryResult GeometryManager();
static XtGeometryResult QueryGeometry();
static void             ChangeManaged();
static void             DeleteChild();

static void    ConstraintInitialize();
static Boolean ConstraintSetValues();

/* Internal Functions */

/* External Functions */
extern XtGeometryResult _XmMakeGeometryRequest();

#define RESOURCE_DEFAULT  -62657


/*
 *  Panel resources.
 */
static XtResource resources[] = 
{
   {
    XmNmarginWidth, XmCMarginWidth, XmRHorizontalDimension,
    sizeof(Dimension),
    XtOffset(XmPanelWidget, bulletin_board.margin_width),
    XmRImmediate, (caddr_t) RESOURCE_DEFAULT
   },
   {
    XmNmarginHeight, XmCMarginHeight, XmRVerticalDimension,
    sizeof(Dimension),
    XtOffset(XmPanelWidget, bulletin_board.margin_height),
    XmRImmediate, (caddr_t) RESOURCE_DEFAULT
   },
   {
      XmNhorizontalSpacing, XmCSpacing, XmRHorizontalDimension,
      sizeof(Dimension),
      XtOffset (XmPanelWidget, panel.horizontal_spacing), 
      XmRImmediate, (caddr_t) 0
   },
   {
      XmNverticalSpacing, XmCSpacing, XmRVerticalDimension,
      sizeof(Dimension),
      XtOffset (XmPanelWidget, panel.vertical_spacing), 
      XmRImmediate, (caddr_t) 0
   },

};


/*  Definition for resources that need special processing in get values  */

static XmSyntheticResource syn_resources[] =
{
   { XmNhorizontalSpacing,
     sizeof (Dimension),
     XtOffset (XmPanelWidget, panel.horizontal_spacing), 
     _XmFromHorizontalPixels,
     _XmToHorizontalPixels },

   { XmNverticalSpacing,
     sizeof (Dimension),
     XtOffset (XmPanelWidget, panel.vertical_spacing), 
     _XmFromVerticalPixels,
     _XmToVerticalPixels },
};


/*  The constraint resource list  */

static XtResource constraints[] =
{
   {
      XmNrow, XmCRow XmRInt, sizeof(int),		/* XmCOffset? */
      XtOffset(XmPanelPosPtr, panel.v.pos),
      XmRImmediate, (caddr_t) RESOURCE_DEFAULT
   },
   {
      XmNcolumn, XmCColumn XmRInt, sizeof(int),
      XtOffset(XmPanelPosPtr, panel.h.pos),
      XmRImmediate, (caddr_t) RESOURCE_DEFAULT
   },
   {
      XmNvFlex, XmCVFlex XmRInt, sizeof(int),
      XtOffset(XmPanelPosPtr, panel.v.flex),
      XmRImmediate, (caddr_t) 1
   },
   {
      XmNhFlex, XmCHFlex XmRInt, sizeof(int),
      XtOffset(XmPanelPosPtr, panel.h.flex),
      XmRImmediate, (caddr_t) 1
   },
   {
      XmNvAlign, XmCVAlign, XmRInt, sizeof(int),
      XtOffset(XmPanelPosPtr, panel.v.align),
      XmRImmediate, (caddr_t) 1
   },
   {
      XmNhAlign, XmCHAlign XmRInt, sizeof(int),
      XtOffset(XmPanelPosPtr, panel.h.align),
      XmRImmediate, (caddr_t) 1
   },
};


/*
 *	Definition for constraint resources that need special
 *	processing in get values
static XmSyntheticResource syn_constraint_resources[] =
{
   {  XmNrightOffset,
      sizeof (int),
      XtOffset(XmPanelConstraintPtr, panel.att[RIGHT].offset),
     _XmFromHorizontalPixels,
     _XmToHorizontalPixels },
};
*/

/*  Static initialization of the attached dialog box widget class record.  */

externaldef(xmpanelclassrec) XmPanelClassRec xmPanelClassRec =
{
	{                    /* core_class fields */
		(WidgetClass) &xmBulletinBoardClassRec,	/* superclass */
		"XmPanel",			/* class_name */
		sizeof(XmPanelRec),		/* widget_size */
		NULL,				/* class_initialize */
		NULL,				/* class init part proc */
		False,				/* class_inited */
		Initialize,			/* initialize */
		NULL,				/* initialize_notify */
		Realize,			/* realize */
		NULL,				/* actions */
		0,				/* num_actions */
		resources,			/* resources */
		XtNumber(resources),		/* num_resources */
		NULLQUARK,			/* xrm_class */
		False,				/* compress_motion */
		XtExposeCompressMaximal,	/* compress_exposure */
		False,				/* compress_enterleave */
		False,				/* visible_interest */
		Destroy,			/* destroy */
		Resize,				/* resize */
		Redisplay,			/* expose */
		SetValues,			/* set_values */
		NULL,				/* set_values_hook */
		SetValuesAlmost,		/* set_values_almost */
		NULL,				/* get_values_hook */
		NULL,				/* accept_focus */
		XtVersion,			/* version */
		NULL,				/* callback_private */
		XtInheritTranslations,		/* tm_table */
		QueryGeometry,			/* Query Geometry proc */
		NULL,				/* disp accelerator */
		NULL,				/* extension */    
	},			

	{                    /* composite_class fields */
		GeometryManager,		/* geometry_manager */
		ChangeManaged,			/* change_managed */
		XtInheritInsertChild,		/* insert_child */
		DeleteChild,			/* delete_child */
		NULL,				/* extension */
	},			

	{                    /* constraint_class fields */
		constraints,			/* constraint resource */
		XtNumber(constraints),		/* number of constraints */
		sizeof(XmPanelConstraintRec),	/* size of constraint */
		ConstraintInitialize,		/* initialization */
		NULL,				/* destroy proc */
		ConstraintSetValues,		/* set_values proc */
		NULL,				/* extension */
	},			

	{                        /* manager_class fields */
		XtInheritTranslations,		/* translations */
		syn_resources,			/* syn_resources */
		XtNumber(syn_resources),	/* num_syn_resources */
		NULL,				/* syn_cont_resources */
		0,				/* num_syn_cont_resources */
		XmInheritParentProcess,		/* parent_process */
		NULL,				/* extension */
	},			

	{                        /* bulletin_board_class fields */
		FALSE,				/* always_install_accelerators*/
		NULL,				/* geo_matrix_create */
		NULL,				/* extension */
	},			

	{                        /* panel_class fields */
		NULL,				/* extension */
	}
};


externaldef(xmpanelwidgetclass) WidgetClass 
    xmPanelWidgetClass = (WidgetClass) &xmPanelClassRec;

static void
Initialize (req, new)
XmPanelWidget req, new;
{
	new->panel.first_child = NULL;

	/* Undo the stuff that our superclass did */

	if (req->core.width)
		new->panel.initial_width = TRUE;
	else
		new->panel.initial_width = FALSE;

	if (req->core.height)
		new->panel.initial_height = TRUE;
	else
		new->panel.initial_height = FALSE;

	/* Set up for shadow drawing */

	new->bulletin_board.old_width = XtWidth(new);
	new->bulletin_board.old_height = XtHeight(new);
	new->bulletin_board.old_shadow_thickness =new->manager.shadow_thickness;

	new->panel.rows = 0;
	new->panel.cols = 0;
	new->panel.rowheight = 0;	/* Arrays of row & col sizes */
	new->panel.colwidth = 0;
	new->panel.rowflex = 0;		/* Arrays of row, column flexibilities*/
	new->panel.colflex = 0;
}

static void
Destroy(w)
XmPanelWidget w;
{
	XtFree(new->panel.rowheight);
	XtFree(new->panel.colwidth);
	XtFree(new->panel.rowflex);
	XtFree(new->panel.colflex);
}

static void
ConstraintInitialize(req, new)
Widget req, new;
{
	XmPanelWidget		pw = (XmPanelWidget) XtParent(new);
	XmPanelConstraint	nc = GetPanelConstraint(new);

	v.align &= XmPanelAlignGrow;
	h.align &= XmPanelAlignGrow;

	if (nc.v.pos > pw->panel.rows)
		SetRowCount(nc.v.pos);
	if (nc.v.pos > pw->panel.rows)
		SetColCount(nc.h.pos);
}

static XtGeometryResult
GeometryManager(w, desired, allowed)
Widget			w;
XtWidgetGeometry	*desired;
XtWidgetGeometry	*allowed;
{
	int			size_req;
	XtGeometryResult	size_a = XtGeometryNo;
	XmPanelWidget		pw = (XmPanelWidget) XtParent(w);

	/*  Decide what to do based on the request mask  */
	if (desired->request_mode & (CWX | CWY))
		return XtGeometryNo;

	if (desired->request_mode & (CWWidth | CWHeight | CWBorderWidth))
	{
		if (desired->request_mode & XtCWQueryOnly)
			return XtGeometryYes;

		ChangeChildGeometry(pw, w, desired);
		PlaceChildren(pw, NULL, NULL, w, desired);

		if (pw->bulletin_board.old_shadow_thickness
		 && (pw->bulletin_board.old_width != pw->core.width
		     || pw->bulletin_board.old_height != pw->core.height))
		{
			/* We had a shadow and resized ourselves */
			_XmClearShadowType(
				pw,
				pw->bulletin_board.old_width,
				pw->bulletin_board.old_height,
				pw->bulletin_board.old_shadow_thickness,
				0
			);
		}
		pw->bulletin_board.old_width = pw->core.width;
		pw->bulletin_board.old_height = pw->core.height;
		pw->bulletin_board.old_shadow_thickness =
		pw->manager.shadow_thickness;
	}

	return XtGeometryYes;
}

static XtGeometryResult
QueryGeometry(pw, req, ret)
XmPanelWidget pw;
XtWidgetGeometry *req, *ret;
{
	Dimension	w, h;
	Boolean		good_width = FALSE, good_height = FALSE;

	/*
	CalcPanelSize(pw, &w, &h);
	*/

	ret->request_mode = 0;

	/*
	 * Set the return sizes appropriately.
	 */
	switch (pw->bulletin_board.resize_policy)
	{
	case XmRESIZE_NONE:
		ret->width = pw->core.width;
		ret->height = pw->core.height;
		break;
	case XmRESIZE_GROW:
		ret->width = MAX(w, pw->core.width);
		ret->height = MAX(h, pw->core.height);
		break;
	case XmRESIZE_ANY:
		ret->width = w;
		ret->height = h;
		break;
	default:
		/*This is an error condition*/ ;
		break;
	}

	/*
	 * Handle the request.
	 */
	if (req->request_mode & CWWidth)
	{
		switch (pw->bulletin_board.resize_policy)
		{
		case XmRESIZE_NONE:
			if (req->width == pw->core.width)
				good_width = TRUE;
			else
				ret->request_mode |= CWWidth;
			break;
		case XmRESIZE_GROW:
			if (req->width >= pw->core.width)
				good_width = TRUE;
			else
				ret->request_mode |= CWWidth;
			break;
		case XmRESIZE_ANY:
			if (req->width >= w)
				good_width = TRUE;
			else
				ret->request_mode |= CWWidth;
			break;
		}
	}

	if (req->request_mode & CWHeight)
	{
		switch (pw->bulletin_board.resize_policy)
		{
		case XmRESIZE_NONE:
			if (req->height == pw->core.height)
				good_height = TRUE;
			else
				ret->request_mode |= CWHeight;
			break;
		case XmRESIZE_GROW:
			if (req->height >= pw->core.height)
				good_height = TRUE;
			else
				ret->request_mode |= CWHeight;
			break;
		case XmRESIZE_ANY:
			if (req->height >= h)
				good_height = TRUE;
			else
				ret->request_mode |= CWHeight;
			break;
		}
	}

	/*
	 * Set the return value.
	 */
	if (good_width && good_height)
		return XtGeometryYes;
	else if (!good_width && !good_height)
		return XtGeometryNo;
	else
		return XtGeometryAlmost;
}

/*
 *	Resize
 *	This routine is called by the parent's geometry manager after it
 *	has ok'd the resize request AND resized the panel window.  This 
 *	routine is responsible for implementing the size given.
 */
static void
Resize(pw)
XmPanelWidget pw;
{
	Boolean		draw_shadow = False;

	/* clear the shadow if its needed (will check if its now larger) */
	_XmClearShadowType(
			pw,
			pw->bulletin_board.old_width,
			pw->bulletin_board.old_height,
			pw->bulletin_board.old_shadow_thickness,
			0
		);

	/*
	 * If it is now smaller, redraw the shadow since there may not be a
	 * redisplay
	 */
	if (pw->bulletin_board.old_height > pw->core.height
	 || pw->bulletin_board.old_width > pw->core.width)
		draw_shadow = True;

	pw->bulletin_board.old_width = pw->core.width;
	pw->bulletin_board.old_height = pw->core.height;
	pw->bulletin_board.old_shadow_thickness = pw->manager.shadow_thickness;

	PlaceChildren (pw, NULL, NULL, NULL, NULL);

	if (draw_shadow
	 && XtIsRealized(pw)
	 && pw->manager.shadow_thickness)
		/* pop-out not pop-in */
		_XmDrawShadow(
			XtDisplay(pw),
			XtWindow(pw),
			pw->manager.top_shadow_GC,
			pw->manager.bottom_shadow_GC,
			pw->manager.shadow_thickness,
			0,
			0,
			pw->core.width,
			pw->core.height
		);
}

static void
Realize(pw, m, a)
XmPanelWidget pw;
Mask *m;
XSetWindowAttributes *a;
{
	if (!XtWidth(pw))
		XtWidth(pw) = 10;
	if (!XtHeight(pw))
		XtHeight(pw) = 10;

	(*(xmBulletinBoardClassRec.core_class.realize)) (pw, m, a);
}

static void
Redisplay(pw, event, region)
XmPanelWidget pw;
XEvent *event;
Region region;
{
	_XmRedisplayGadgets(pw, event, region);

	if (pw->manager.shadow_thickness)
		_XmDrawShadowType(
			pw,
			pw->bulletin_board.shadow_type,
			XtWidth(pw),
			XtHeight(pw),
			pw->manager.shadow_thickness,
			0,
			pw->manager.top_shadow_GC,
			pw->manager.bottom_shadow_GC
		);
}


static Boolean
CalcPanelSizeWithChange(pw, w, h, c, g)
XmPanelWidget pw;
Dimension * w;
Dimension * h;
Widget c;
XtWidgetGeometry *g;
{
}

/*
 *	CalcPanelSize
 *	Find size of a bounding box which will include all of the children.
 */
static void
CalcPanelSize(pw, w, h)
XmPanelWidget	pw;
Dimension	*w;
Dimension	*h;
{
	Widget child;
	Dimension junkh = pw->core.height;
	Dimension junkw = pw->core.width;
	XmPanelConstraint fc;
	int tmp;

	if (h == NULL)
		h = &junkh;
	if (w == NULL)
		w = &junkw;

	for (
		child = pw->panel.first_child;
		child != NULL;
		child = fc->next_sibling
	)
	{
		if (!XtIsManaged (child))
			break;

		fc = GetPanelConstraint(child);

		/*
		CalcEdgeValues(child, False, NULL, NULL, w, h);
		SyncEdges(pw, child, w, h, NULL, NULL);
		*/
	}
}

/*
 *	PlaceChildren
 *	Position all children according to their constraints.  
 *      Return desired width and height.
 */
static void
PlaceChildren (pw, w, h, instigator, inst_geometry)
XmPanelWidget pw;
Dimension * w;
Dimension * h;
Widget instigator;
XtWidgetGeometry *inst_geometry;
{
	XtWidgetGeometry g;
	Widget child;
	register XmPanelConstraint c;
	int height, width;
	Dimension junkh = pw->core.height;
	Dimension junkw = pw->core.width;

	if (h == NULL) h = &junkh;
	if (w == NULL) w = &junkw;

	for (
		child = pw->panel.first_child;
		child != NULL;
		child = c->next_sibling
	) 
	{
		if (!XtIsManaged (child))
			break;

		c = GetPanelConstraint(child);

		CalcEdgeValues(
			child,
			TRUE,
			instigator,
			inst_geometry, 
			NULL,
			NULL
		);

		width = c->att[RIGHT].value - c->att[LEFT].value -
				2 * ((RectObj) child)->rectangle.border_width;
		height = c->att[BOTTOM].value - c->att[TOP].value -
				2 * ((RectObj) child)->rectangle.border_width;

		if (width <= 0)
			width = 1;
		if (height <= 0)
			height = 1;

		g.x = c->att[LEFT].value;
		g.y = c->att[TOP].value;
		g.width = width;
		g.height = height;
		g.request_mode = 0;

		if (g.x != ((RectObj) child)->rectangle.x) 
			g.request_mode |= CWX;
		if (g.y != ((RectObj) child)->rectangle.y) 
			g.request_mode |= CWY;
		if (g.width != ((RectObj) child)->rectangle.width) 
			g.request_mode |= CWWidth;
		if (g.height != ((RectObj) child)->rectangle.height) 
			g.request_mode |= CWHeight;


		if (g.request_mode)
			_XmConfigureObject(
				child,
				g.x,
				g.y,
				g.width, 
				g.height,
				child->core.border_width
			);

		*w = MAX(
			(int) *w,
			(int) c->att[RIGHT].value + GetPanelOffset(pw, RIGHT, c->att)
		);
		*h = MAX(
			(int) *h, 
			(int) c->att[BOTTOM].value + GetPanelOffset(pw, BOTTOM, c->att)
		);
	}
}

/*
 *	ChangeManaged
 *	Something changed in the set of managed children, so place the
 *	children and change the panel widget size to reflect new size,
 *	if possible.
 */
static void
ChangeManaged(pw)
XmPanelWidget pw;
{
	XtWidgetGeometry g;
	int grow_ok, shrink_ok;

	if (!XtIsRealized(pw))
	{
		/* First time through with a size specified by the user */
		Dimension w = 0, h = 0;

		g.request_mode = 0;
		g.width = pw->core.width;
		g.height = pw->core.height;

		if (!pw->panel.initial_width && pw->panel.initial_height)
		{
			CalcPanelSize(pw, &w, NULL);
			g.width = w;
			g.request_mode |= CWWidth;
		}
		else if (pw->panel.initial_width && !pw->panel.initial_height)
		{
			CalcPanelSize(pw, NULL, &h);
			g.height = h;
			g.request_mode |= CWHeight;
		}
		else if (!pw->panel.initial_width && !pw->panel.initial_height)
		{
			CalcPanelSize(pw, &w, &h);
			g.width = w;
			g.height = h;
			g.request_mode |= (CWWidth | CWHeight);
		}

		if (!g.width)
		{
			g.width = 10;
			g.request_mode |= CWWidth;
		}

		if (!g.height)
		{
			g.height = 10;
			g.request_mode |= CWHeight;
		}

		if (g.request_mode != 0) 
			_XmMakeGeometryRequest(pw, &g);

		PlaceChildren (pw, NULL, NULL, NULL, NULL);

	}
	else
	{
		g.width = 0;
		g.height = 0;
		CalcPanelSize(pw, &g.width, &g.height);

		g.request_mode = 0;

		grow_ok   = pw->bulletin_board.resize_policy != XmRESIZE_NONE;
		shrink_ok = pw->bulletin_board.resize_policy == XmRESIZE_ANY;


		if ((g.width > pw->core.width && grow_ok)
		 || (g.width < pw->core.width && shrink_ok)) 
		{
			g.request_mode |= CWWidth;
		}

		if ((g.height > pw->core.height && grow_ok)
		 || (g.height < pw->core.height && shrink_ok)) 
		{
			g.request_mode |= CWHeight;
		}

		if (!g.width)
		{
			g.width = 1;
			g.request_mode |= CWWidth;
		}

		if (!g.height)
		{
			g.height = 1;
			g.request_mode |= CWHeight;
		}

		if (g.request_mode != 0) 
			_XmMakeGeometryRequest(pw, &g);

		if (g.request_mode != 0) 
			_XmMakeGeometryRequest(pw, &g);

		PlaceChildren (pw, NULL, NULL, NULL, NULL);

		/*
		 *  Clear shadow if necessary.
		 */
		if (pw->bulletin_board.old_shadow_thickness 
		&& ((pw->bulletin_board.old_width != pw->core.width) ||
		    (pw->bulletin_board.old_height != pw->core.height)))
		{
			_XmClearShadowType (pw, pw->bulletin_board.old_width,
			pw->bulletin_board.old_height,
			pw->bulletin_board.old_shadow_thickness, 0);
		}
	}

	pw->bulletin_board.old_width = pw->core.width;
	pw->bulletin_board.old_height = pw->core.height;
	pw->bulletin_board.old_shadow_thickness =
				pw->manager.shadow_thickness;
}                       

/*
 *	ChangeChildGeometry
 *	Returns whether to honor widget w's resize request; only returns 
 *	False if resize would require panel to change size but it cannot.
 *
 *	Panel changes size as a side effect.
 */
static Boolean
ChangeChildGeometry(pw, w, desired)
XmPanelWidget		pw;
Widget			w;
XtWidgetGeometry*	desired;
{
	XtWidgetGeometry	g;
	Boolean			answer = TRUE;
	int			grow_ok, shrink_ok;

	g.request_mode = 0;
	g.width = 0;
	g.height = 0;

	grow_ok   = pw->bulletin_board.resize_policy != XmRESIZE_NONE;
	shrink_ok = pw->bulletin_board.resize_policy != XmRESIZE_NONE && 
	pw->bulletin_board.resize_policy != XmRESIZE_GROW;

	if (CalcPanelSizeWithChange (pw, &g.width, &g.height, w, desired)) 
	{
		if ((g.width > pw->core.width && grow_ok)
		 || (g.width < pw->core.width && shrink_ok)) 
			g.request_mode |= CWWidth;

		if ((g.height > pw->core.height && grow_ok)
		 || (g.height < pw->core.height && shrink_ok)) 
			g.request_mode |= CWHeight;

		if (g.request_mode != 0)  
			if (_XmMakeGeometryRequest (pw, &g) == XtGeometryNo) 
				answer = FALSE;
	}

	return (answer);
}

/*
 *	DeleteChild
 *	Delete a single widget from a parent widget
 */
static void
DeleteChild(child)
Widget child;
{
	XmPanelWidget			pw = (XmPanelWidget)XtParent(child);
	Widget				w;
	register XmPanelConstraint	c;
	WidgetClass			class;

	/* Use our superclass's composite delete proc to delete the child  */
	(*(((CompositeWidgetClass)XtClass(pw))->composite_class.delete_child))(
				child
			);
}

/*
 *	SetValues
 */
static Boolean
SetValues(old, req, new)
XmPanelWidget old, req, new;
{
	Dimension w = 0;
	Dimension h = 0;

	/* Undo any help we got from our superclass */
	new->core.width = req->core.width;
	new->core.height = req->core.height;

	if (XtIsRealized(new))
	{
		/* SetValues of width and/or height = 0, signals the panel to */
		/* recompute its bounding box and grow if it needs.           */

		if (XtWidth(new) != XtWidth(old)
		 || XtHeight(new) != XtHeight(old))
		{
			if ((XtWidth(new) == 0) || (XtHeight(new) == 0))
			{
				CalcPanelSize (new, &w, &h);
				if (XtWidth(new) == 0)
					XtWidth(new) = w;
				if (XtHeight(new) == 0)
					XtHeight(new) = h;
			} 
			else
			{
				w = XtWidth(new);
				h = XtHeight(new);
			}
		}


		/*  If default distance has changed, recalculate size.  */
		if (new->panel.horizontal_spacing != old->panel.horizontal_spacing
		 || new->panel.vertical_spacing != old->panel.vertical_spacing)
		{
			CalcPanelSize(new, &w, &h);
			XtWidth(new) = w;
			XtHeight(new) = h;
		}
	}
	else if (XtWidth(new) != XtWidth(old)
		|| XtHeight(new) != XtHeight(old))
	{
		if (XtWidth(new) != XtWidth(old))
			new->panel.initial_width = TRUE;
		if (XtHeight(new) != XtHeight(old))
			new->panel.initial_height = TRUE;
	}

	return False;
}

static void SetValuesAlmost(old, new, req, rep)
XmPanelWidget old, new;
XtWidgetGeometry *req, *rep;
{
	if (!rep->request_mode)
	{
		PlaceChildren(new, NULL, NULL, NULL, NULL);
		req->request_mode = 0;
		req->x = new->core.x;
		req->y = new->core.y;
		req->width = new->core.width;
		req->height = new->core.height;
		req->border_width = new->core.border_width;
	}
	else
	{
		if (rep->request_mode & CWWidth)
			new->core.width = rep->width;
		if (rep->request_mode & CWHeight)
			new->core.height = rep->height;
		if (rep->request_mode & CWBorderWidth)
			new->core.border_width = rep->border_width;

		PlaceChildren(new, NULL, NULL, NULL, NULL);
		req->request_mode = 0;
	}
}

/*
 *	ConstraintSetValues
 *	If any values change, what we do is place everything again.
 */
static Boolean
ConstraintSetValues (old, ref, new)
register Widget old, ref, new;
{
	XmPanelWidget			pw = (XmPanelWidget) XtParent(new);
	register XmPanelConstraint	oldc = GetPanelConstraint(old),
	register XmPanelConstraint	newc = GetPanelConstraint(new);

	/*
	if (error in constraint xyz....)
	{
		_XmWarning (new, "bad constraint value");
		newc->xyz = oldc->xyz;
	}
	 */

#define NE(x) (oldc->x != newc->x)
#define ANY(x) (NE(v.x) || NE(h.x))

	if (ANY(pos) || ANY(align))
	{
		/* Put unlikely values into x and y to assure geometry request*/
		new->core.x = new->core.y = RESOURCE_DEFAULT;
	}

	return (False);
}

/*
 *	XmCreatePanel
 *	Create an instance of a panel and return the widget id.
 */
#ifdef _NO_PROTO
Widget
XmCreatePanel (parent, name, arglist, argcount)
Widget		parent;
char*		name;
ArgList		arglist;
Cardinal	argcount;

#else /* _NO_PROTO */

Widget
XmCreatePanel(
	Widget parent,
	char *name,
	ArgList arglist,
	Cardinal argcount
)
#endif /* _NO_PROTO */
{
	return XtCreateWidget(
			name,
			xmPanelWidgetClass,
			parent,
			arglist,
			argcount
		);
}

/*
 *	XmCreatePanelDialog
 *	Create an instance of a panel dialog and return the widget id.
 */
#ifdef _NO_PROTO
Widget
XmCreatePanelDialog(parent, name, arglist, argcount)
Widget parent;
char * name;
ArgList arglist;
Cardinal argcount;

#else /* _NO_PROTO */

Widget
XmCreatePanelDialog(
	Widget		parent,
	char		*name,
	ArgList		arglist,
	Cardinal	argcount
)
#endif /* _NO_PROTO */
{
	Widget	panel_shell;
	Widget	panel;
	Arg	shell_arglist[1];
	char	*ds_name;

	/*  Create a pop-up shell for the panel box.  */

	/* cobble up a name */
	ds_name = XtCalloc(strlen(name)+DIALOG_SUFFIX_SIZE+1, sizeof(char));
	strcpy(ds_name, name);
	strcat(ds_name, DIALOG_SUFFIX);

	/* create the widget, allow it to change sizes */
	XtSetArg(shell_arglist[0], XmNallowShellResize, True);
	panel_shell = XmCreateDialogShell(parent, ds_name, shell_arglist, 1);

	XtFree(ds_name);

	/* Create the widget */

	panel = XtCreateWidget(
			name,
			xmPanelWidgetClass, 
			panel_shell,
			arglist,
			argcount
		);
	XtAddCallback(
		panel,
		XmNdestroyCallback,
		_XmDestroyParentCallback,
		NULL
	);
	return panel;
}
