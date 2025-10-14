/*
 * Walk through a maze in 3-D
 */
#include	<stdio.h>
#include	<stdlib.h>
#include	<unistd.h>
#include	<time.h>
#include	<limits.h>

#include	"maze.hxx"

#include	<openui.h>
#include	"mazewalk.h"

MazeC*		newmaze(NewMazeT* msg);
void		getview(MazeC* maze, GetViewT* msg);

#define	FEAT_COIN	2

main(int argc, char** argv)
{
	OuiInstId	session;
	OuiInstId	module;
	mazewalkT	msgbuf;
	OuiDeclId	msg;
	MazeC*		maze = 0;

	if ((session = OuiInitialise(&argc, argv)) == OuiIdNull
	 || session == OuiIdBad
	 || (module = OuiInstantiate(session, mazewalkId)) == OuiIdNull
	 || module == OuiIdBad)
	{
		OuiTerminate(0);
		exit(EXIT_FAILURE);
	}

	for (;;)
	{
		msg = OuiGetMessage(&msgbuf, sizeof(msgbuf));
		switch (msg)
		{
		case OuiMsgExitApplicationId:
		case OuiMsgCloseId:
			OuiTerminate(session);
			exit(EXIT_SUCCESS);

		case NewMazeId:
			delete maze;
			maze = newmaze(&msgbuf.NewMaze);
			break;

		case GetViewId:
			getview(maze, &msgbuf.GetView);
			break;
		}
	}
}

char*	dirname[4] =
{
	"down",
	"left",
	"up",
	"right"
};

MazeC*
newmaze(NewMazeT* msg)
{
	MazeC*		maze = new MazeC(msg->rows, msg->cols);
	GetViewT	viewmsg;

	/*
	 * Drop coins in about three quarters of the cells:
	 */
	for (int r = 0; r < msg->rows; r++)
		for (int c = 0; c < msg->cols; c++)
			if (oneof(4) != 3)
				maze->setfeat(maze->loc(r, c), FEAT_COIN, TRUE);

	/*
	 * Fake up a GetView message for getview to answer:
	 */
	viewmsg.sender = msg->sender;
	viewmsg.View.x = 0;
	viewmsg.View.x = oneof(msg->cols);
	viewmsg.View.y = 0;
	viewmsg.View.dir = DOWN;

	/* Show the maze on the terminal screen: */
	maze->printtext(viewmsg.View.x, viewmsg.View.y);

	getview(maze, &viewmsg);
	return maze;
}

void
getview(MazeC* maze, GetViewT* msg)
{
	ViewingWallsT	v;
	ViewingLengthT	l;
	ViewingCoinsT	c;
	uint		pos;

	/*
	printf(
		"View from %d,%d, looking %s\n",
		msg->View.x, msg->View.y,
		dirname[msg->View.dir]
	);
	*/
	v.View = msg->View;

	/*
	 * Pick up the coin here!
	 */
	maze->setfeat(maze->loc(msg->View.y, msg->View.x), FEAT_COIN, FALSE);

	/*
	 * Look down the corridoor:
	 */
	for (l.Length = 0; l.Length < 8; l.Length++)
	{
		pos = maze->loc(msg->View.y, msg->View.x);

		v.LeftWalls[l.Length] = 
			maze->walled(pos, (msg->View.dir+NUMDIR-1)%NUMDIR);
		v.RightWalls[l.Length] = 
			maze->walled(pos, (msg->View.dir+1)%NUMDIR);

		c.Coins[l.Length] = maze->feature(pos, FEAT_COIN);

		if (maze->walled(pos, msg->View.dir))	// facing wall, done.
			break;
	/*
		printf(
			"\tcell %d,%d: left %s, right %s\n",
			msg->View.x,
			msg->View.y,
			v.LeftWalls[l.Length] ? "wall" : "passage",
			v.RightWalls[l.Length] ? "wall" : "passage"
		);
	*/

		switch (msg->View.dir)
		{
		case Down:	++msg->View.y; break;
		case Left:	--msg->View.x; break;
		case Up:	--msg->View.y; break;
		case Right:	++msg->View.x; break;
		}
	}
	for (int i = l.Length+1; i < 8; i++)
		c.Coins[i] = FALSE;
	l.Length++;

	OuiQueueMessage(msg->sender, ViewingLengthSig, &l);
	OuiQueueMessage(msg->sender, ViewingWallsSig, &v);
	OuiQueueMessage(msg->sender, ViewingCoinsSig, &c);
}
