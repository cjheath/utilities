#include	<ndir.h>
#include	<termio.h>
#include	<sys/types.h>
#include	<osfcn.h>

// CTI includes
#include	"types.hxx"
#include	"assert.hxx"
#include	"vector.hxx"
#include	"rect.hxx"
#include	"lkey.hxx"
#define	Key	LKey
#include	"win.hxx"
#include	"screen.hxx"
#include	"mgdwin.hxx"
#include	"mscreen.hxx"
#include	"ctimgr.hxx"

#include	"job.hxx"

#include	<signal.h>

termio		tty;
MScreen*	screenp;

void
interrupt(int)
{
	delete screenp;
	exit(0);
}

main()
{
	signal(SIGINT, interrupt);

	ioctl(0, TCGETA, &tty);
	screenp = new MScreen();
	CTIInstall(screenp);
	screenp->SetCap(WC_PASSCTLCHARS, 1);
	screenp->Clear();
	screenp->SkipEnd();

	Job*	j1 = new Job();
	Job*	j2 = new Job();

	Job::Run();

	delete screenp;
}

void
message(char* s, ...)
{
	printf(s, 0, 0);
}
