/*
 *	Jetstream prototype Motif Panel widget
 *
 *	The Panel widget lays out children in a grid, with constraints that
 *	specify position, stretchability and justification of the children.
 */

#ifndef _XmPanelP_h
#define _XmPanelP_h


#include <Xm/Panel.h>
#include <Xm/BulletinBP.h>

typedef struct _XmPanelPosRec
{
	int	pos;	/* Row or column */
	int	align;	/* Alignment within cell */
	int	flex;	/* Flexibility when stretched */
}
	XmPanelPosRec, *XmPanelPosPtr;

typedef struct _XmPanelConstraintPart
{
	XmPanelPosRec	v, h;
	Widget		next_sibling;
}
	XmPanelConstraintPart, *XmPanelConstraint;

typedef struct _XmPanelConstraintRec
{
	XmManagerConstraintPart	manager;
	XmPanelConstraintPart	panel;
}
	XmPanelConstraintRec, * XmPanelConstraintPtr;


/*  Panel class structure  */

typedef struct _XmPanelClassPart
{
	int	foo;	/*  No new fields needed  */
} XmPanelClassPart;


/*  Full class record declaration for panel class  */

typedef struct _XmPanelClassRec
{
	CoreClassPart			core_class;
	CompositeClassPart		composite_class;
	ConstraintClassPart		constraint_class;
	XmManagerClassPart		manager_class;
	XmBulletinBoardClassPart	bulletin_board_class;
	XmPanelClassPart		panel_class;
}
	XmPanelClassRec;

externalref XmPanelClassRec xmPanelClassRec;


/*  The Panel instance record  */

typedef struct _XmPanelPart
{
	Dimension	horizontal_spacing;
	Dimension	vertical_spacing;
	Widget		first_child;

	int		rows, cols;
	int		*rowheight;	/* Arrays of row & col sizes */
	int		*colwidth;
	int		*rowflex;	/* Array of row, column flexibilities */
	int		*colflex;
}
	XmPanelPart;


/*  Full instance record declaration  */

typedef struct _XmPanelRec
{
   CorePart	  core;
   CompositePart  composite;
   ConstraintPart constraint;
   XmManagerPart  manager;
   XmBulletinBoardPart  bulletin_board;
   XmPanelPart     panel;
} XmPanelRec;


#endif /* _XmPanelP_h */
/* DON'T ADD ANYTHING AFTER THIS #endif */
