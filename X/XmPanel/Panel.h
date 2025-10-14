/*
 *	Jetstream prototype Motif Panel widget
 *
 *	The Panel widget lays out children in a grid, with constraints that
 *	specify position, stretchability and justification of the children.
 */

#ifndef _XmPanel_h
#define _XmPanel_h


#include <Xm/BulletinB.h>

/*  Panel Widget  */

externalref WidgetClass xmPanelWidgetClass;

typedef struct _XmPanelClassRec * XmPanelWidgetClass;
typedef struct _XmPanelRec      * XmPanelWidget;

#define	XmPanelAlignCenter	0x0		/* Alignment values */
#define	XmPanelAlignLeft	0x1
#define	XmPanelAlignTop		0x1
#define	XmPanelAlignRight	0x2
#define	XmPanelAlignBottom	0x2
#define	XmPanelAlignGrow	0x3

#define	XmNrow		"row"			/* Constraint resources */
#define	XmNcolumn	"column"
#define	XmNvFlex	"vFlex"
#define	XmNhFlex	"hFlex"
#define	XmNvAlign	"vAlign"
#define	XmNhAlign	"hAlign"

#define	XmCrow		"Row"			/* Resource classes */
#define	XmCcolumn	"Column"
#define	XmCvFlex	"VFlex"
#define	XmChFlex	"HFlex"
#define	XmCvAlign	"VAlign"
#define	XmChAlign	"HAlign"

/* define for Fast Subclassing  */

#ifndef XmIsPanel
#define XmIsPanel(w)	XtIsSubclass(w, xmPanelWidgetClass)
#endif  /* XmIsPanel */


#endif /* _XmPanel_h */
/* DON'T ADD ANYTHING AFTER THIS #endif */
