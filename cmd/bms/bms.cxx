/*
 *	Broadcast message server (using named pipes)
 */
#include	<stdlib.h>
#include	<string.h>
#include	<stdio.h>
#include	<unistd.h>
#include	<sys/types.h>
#include	<sys/stat.h>
#include	<sys/fcntl.h>
#include	<sys/signal.h>
#include	<sys/uio.h>
#include	"bms.hxx"

extern	char*	mktemp(char* templ);

BroadcasterC::BroadcasterC(char* start_server_cmd)
: ifd(-1)
{
	if ((ofd = open(OutBoundPipeName, O_WRONLY)) < 0)
		if (start_server_cmd
		 && !BroadcasterC::StartServer(start_server_cmd))
			return;		// Sorry, can't

	// Make our inbound pipe
	int	old_umask = umask(0);
	inbound_name = strdup(InBoundPipeName);
	(void)mktemp(inbound_name);
	if (mknod(inbound_name, (mode_t)(S_IFIFO|0666), 0)
	 && (ifd = open(inbound_name, O_RDONLY)) < 0)
	{		// Failed
		perror(inbound_name);
		umask(old_umask);
		close(ofd);
		free(inbound_name);
		return;
	}
	umask(old_umask);

	// Say hi
	Send(BMS_HELLO, strlen(inbound_name), inbound_name);
}

int
BroadcasterC::StartServer(char* start_server_cmd)
{
	int		i;
	int		bms_fd;
	int		old_umask = umask(0);

	// Make the server-bound pipe
	if (mknod(OutBoundPipeName, (mode_t)(S_IFIFO|0666), 0))
		goto parent_failed;

	switch (vfork())
	{
	case -1:	// Error, can't fork
		goto parent_failed;

	case 0:		// Child
		for (i = 0; i < _NFILE; i++)
			close(i);
		signal(SIGINT, (void (*)(int))SIG_IGN);
		signal(SIGQUIT, (void (*)(int))SIG_IGN);
#if	defined(SIGTSTP)
		signal(SIGTSTP, (void (*)(int))SIG_IGN);
#endif
		if ((bms_fd = open(OutBoundPipeName, O_RDONLY)) < 0)
			goto child_failed;
		execlp("sh", "/bin/sh", "-c", start_server_cmd, (char*)0);
child_failed:	unlink(OutBoundPipeName);	// So parent fails
		_exit(1);	// Rats...
		// Not Reached

	default:	// Parent
		break;
	}

	if ((ofd = open(OutBoundPipeName, O_WRONLY)) < 0)
	{
parent_failed:
		perror(OutBoundPipeName);
		umask(old_umask);
		return 0;
	}
	umask(old_umask);
	return 1;
}

BroadcasterC::~BroadcasterC()
{
	if (ifd >= 0)
		close(ifd);
	if (ofd >= 0)
		close(ofd);
	if (inbound_name)
	{
		unlink(inbound_name);
		free(inbound_name);
	}
}

void
BroadcasterC::Send(short msg, short size, void* buf)
{
	static	struct iovec	vec[3] =
	{
		{ (caddr_t)0, sizeof(short) },	// Msg
		{ (caddr_t)0, sizeof(short) },	// Size
		{ (caddr_t)0, 0 },		// Buf
	};

	vec[0].iov_base = (caddr_t)&msg;
	vec[1].iov_base = (caddr_t)&size;
	vec[2].iov_len = size;
	vec[2].iov_base = (caddr_t)buf;
	writev(ofd, vec, 3);
}

short
BroadcasterC::Receive(short& size, void*& buf)
{
	return ReceiveFrom(ifd, size, buf);
}

short
BroadcasterC::ReceiveFrom(int fd, short& size, void*& buf)
{
	short		header[2];
	int		to_read = sizeof(header);
	void*		where = header;
	int		r;

	// Read until the header is full
	while ((r = read(fd, where, to_read)) < to_read)
	{
		if (r < 0)
			goto read_error;	// Read
		where = (char*)where + r;
		to_read -= r;
	}

	// Ok, got the header, allocate memory for the buffer
	where = new char[to_read = header[1]];

	// Read until the buffer is full
	while (to_read > 0 && (r = read(fd, where, to_read)) < to_read)
	{
		if (r < 0)
			goto read_error;	// Read
		where = (char*)where + r;
		to_read -= r;
	}

	// When first response received, remove pipe temporary
	if (inbound_name)
	{
		unlink(inbound_name);
		free(inbound_name);
		inbound_name = (char*)0;
	}

	delete buf;

	buf = where;
	size = header[1];
	return header[0];

read_error:
	return 0;
}
