/*
 * Simple serial port connect program, using polling.
 * Use as a template for adding your special commands.
 *
 * All data is passed through, unless you type <newline> ~ C,
 * where C is a command character (currently, only 'q' for quit)
 *
 * (c) Copyright, Clifford Heath, 2010.
 * Free to use or modify with attribution.
 *
 * On OSX, it uses IOKit. Compile using:
 * gcc -framework IOKit -I /Library/Developer/CommandLineTools/SDKs/MacOSX.sdk//System/Library/Frameworks/IOKit.framework/Versions/A/Headers/ -o connect connect.c
 */
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/ioctl.h>
#if defined(__APPLE__)
#include <serial/ioss.h>	// Needed for IOSSIOSPEED in Mac OS X (Non standard baudrate)
#endif

int	non_standard_baud = 0;
int	output_redirected = 0;
int	dump_mode = 0;		// Dump mode displays the data in hexadecimal, chunked into lines by breaking on idle times
int	dump_bytes = 0;		// How many bytes dumped in this line before we auto-LF.
#define	DUMP_ROW	24

#define	BAUDRATE	B115200

struct {
	const char*	name;
	int		rate;
} baudrates[] = {
	{ "50", B50     },
	{ "75", B75     },
	{ "110", B110    },
	{ "134", B134    },
	{ "150", B150    },
	{ "200", B200    },
	{ "300", B300    },
	{ "600", B600    },
	{ "1200", B1200   },
	{ "1800", B1800   },
	{ "2400", B2400   },
	{ "4800", B4800   },
	{ "9600", B9600   },
	{ "19200", B19200  },
	{ "38400", B38400  }
#if defined(B57600)
	,{ "7200", B7200   },
	{ "14400", B14400  },
	{ "28800", B28800  },
	{ "57600", B57600  },
	{ "76800", B76800  },
	{ "115200", B115200 },
	{ "230400", B230400 }
#endif
};

struct termios	setraw(int fd, int speed, const char* tty_name);
void		setclean();
typedef enum {
	ESC_START,	// Ordinary state
	ESC_NEWLINE,	// We've just seen a newline
	ESC_TILDE	// Awaiting a single-char command
}	StateT;
StateT		newstate(StateT state, char c, int tty_fd);
void		show_data(const char* cp, int n);
void		idle();

struct termios	tio_stdin;
const char*	tty_name = 0;

int openraw(const char* tty, int baudrate)
{
	/* Open the serial port in raw mode */
	int tty_fd = open(tty, O_RDWR|O_NONBLOCK);

	if (tty_fd >= 0)
	{
		(void)setraw(tty_fd, baudrate, tty_name);
		fcntl(tty_fd, F_SETFL, 0);
	}
	return tty_fd;
}

int
main(int argc, const char** argv)
{
	int		tty_fd;
	time_t		disconnect_check = 0;
	char		line[1024];
	int		r;
	int		i;
	StateT		state = ESC_NEWLINE;	/* State machine for local escapes */
	int		baudrate = -1;

	if (argc <= 1) {
		fprintf(stderr, "Usage: connect [ -b baudrate ] tty_name\n");
		exit(1);
	}

	argc--; argv++;
	baudrate = BAUDRATE;
	dump_mode = 0;
	while (argc > 0 && **argv == '-')
	{
		if (0 == strcmp("-b", *argv))
		{
			argc -= 2;
			argv += 2;
			for (i = 0; i < sizeof(baudrates)/sizeof(baudrates[0]); i++)
			{
				if (0 == strcmp(baudrates[i].name, argv[-1]))
				{
					baudrate = baudrates[i].rate;
					break;
				}
			}
			if (baudrate == -1)
			{
#ifdef __APPLE__
				baudrate = atoi(*argv);
				non_standard_baud = 1;
#else

				fprintf(stderr, "Baudrate %s is not available\n", *argv);
				exit(1);
#endif
			}
		}
		else if (0 == strcmp("-d", *argv))
		{
			dump_mode = 1;
			argc--; argv++;
		}
	}

	tty_name = *argv;

	/* Open the serial port in raw mode */
	if ((tty_fd = openraw(tty_name, baudrate)) < 0) {
		perror(tty_name);
		exit(1);
	}

	output_redirected = !isatty(1);
	if (!output_redirected)
	{
		/* Set stdin raw and non-blocking, but save previous state to restore */
		tio_stdin = setraw(0, B9600, "stdin");
		// This isn't working, and neither is VMIN/VTIME:
		fcntl(0, F_SETFL, O_NONBLOCK);
	}

	while (1) {
		/* read from the port */
		if (tty_fd >= 0)
		{
			r = read(tty_fd, line, sizeof(line));
			if (r > 0)
			{
				show_data(line, r);
				continue;	// Grab more without delay, if possible
			}
			else if (r < 0)
			{
				if (errno == ENXIO)
				{
					fprintf(stderr, "\r\nDevice %s has disconnected\r\n", tty_name);
					disconnect_check = time((time_t*)0);
					close(tty_fd);
					tty_fd = -1;
				}
				else
				{
					perror(tty_name);
					fprintf(stderr, "\r\nErrno %d\r\n", errno);
				}
			}
		}
		else if (disconnect_check < time((time_t*)0))
		{
			/* Attempt to reconnect */
			tty_fd = openraw(tty_name, baudrate);
			if (tty_fd >= 0)
				fprintf(stderr, "\r\nDevice %s has reconnected\r\n", tty_name);
			else
				disconnect_check = time((time_t*)0);
		}

		if (!output_redirected)
		{
			/* read from the console */
			r = read(0, line, sizeof(line));
			if (r > 0) {
				for (i = 0; i < r; i++)
					state = newstate(state, line[i], tty_fd);
				write(tty_fd, line, r);
			}
		}

		idle();
	}
	setclean();

	return 0;
}

void
show_data(const char* cp, int n)
{
	if (!dump_mode)
	{
		write(1, cp, n);
		return;
	}

	while (n > 0)
	{
		char	buf[20];
		int	ch = *cp++ & 0xFF;
		n--;

		if (++dump_bytes > DUMP_ROW)
		{
			write(1, "\\\r\n", 3);
			dump_bytes = 1;
		}

		snprintf(
			buf, sizeof(buf),
		//	"'%c'=0x"
			"%02X "
		//	, ch >= ' ' && ch < 0x7f ? ch : '?'
			, ch&0xFF
		);
		write(1, buf, strlen(buf));
	}
}

void idle()
{
	if (dump_mode)
	{
		if (dump_bytes > 0 && dump_bytes <= DUMP_ROW)
			write(1, "\r\n", 2);
		dump_bytes = 0;
	}
	usleep(20000);
}

typedef struct {
	int		mask;
	const char*	name;
} ModemBits;
ModemBits	modem_masks[] = {
	{ TIOCM_LE,	"DSR" },		// data set ready/line enable
	{ TIOCM_DTR,	"DTR" },		// data terminal ready
	{ TIOCM_RTS,	"RTS" },		// request to send
	{ TIOCM_ST,	"TD2" },		// secondary transmit
	{ TIOCM_SR,	"RD2" },		// secondary receive
	{ TIOCM_CTS,	"CTS" },		// clear to send
	{ TIOCM_CAR,	"DCD" },		// data carrier detect
	{ TIOCM_RNG,	"RNG" },		// ring
	{ TIOCM_DSR,	"DSR" },		// data set ready
};

void modem_show(int tty_fd)
{
	int	modem_mask = 0;
	if (ioctl(tty_fd, TIOCMGET, &modem_mask) < 0)
	{
		write(1, "Can't\r\n", 7);
		return;
	}
	for (int i = 0; i < sizeof(modem_masks)/sizeof(modem_masks[0]); i++)
	{
		if (modem_mask & modem_masks[i].mask)
		{
			write(2, modem_masks[i].name, 3);
			write(1, " ", 1);
		}
	}
	write(1, "\r\n", 2);
}

void modem_set(int tty_fd, int bits)
{
	int	modem_mask = bits;
	if (ioctl(tty_fd, TIOCMBIS, &modem_mask) < 0)
		write(1, "Can't\r\n", 7);
}

void modem_clear(int tty_fd, int bits)
{
	int	modem_mask = bits;
	if (ioctl(tty_fd, TIOCMBIC, &modem_mask) < 0)
		write(1, "Can't\r\n", 7);
}

StateT
newstate(StateT state, char c, int tty_fd)
{
	switch (state) {
	case ESC_NEWLINE:
		if (c == '~')
			return ESC_TILDE;
		// Fall through
	case ESC_START:
		if (c == '\n' || c == '\r')
			return ESC_NEWLINE;
		return ESC_START;
	case ESC_TILDE:
		switch (c) {
		case '?': modem_show(tty_fd); break;
		case 'R': modem_set(tty_fd, TIOCM_RTS); break;
		case 'r': modem_clear(tty_fd, TIOCM_RTS); break;
		case 'D': modem_set(tty_fd, TIOCM_DTR); break;
		case 'd': modem_clear(tty_fd, TIOCM_DTR); break;

		case 'q':
			setclean();
			exit(0);
		default:
			write(1, "Huh?\r\n", 6);
			return ESC_NEWLINE;
		}
		// REVISIT: Arrange to not forward the data to the remote end
		write(1, "Ok\r\n", 4);
		return ESC_NEWLINE;

	default:
		break;
	}
	return ESC_START;
}

struct termios
setraw(int fd, int speed, const char* tty_name)
{
	struct termios	termios;
	struct termios	orig;
	if (tcgetattr(fd, &orig) < 0) {
		perror(tty_name);
		exit(1);
	}
	termios = orig;

	termios.c_ospeed =
	termios.c_ispeed = non_standard_baud ? BAUDRATE : speed;
	termios.c_iflag = IGNBRK	/* ignore BREAK condition */
			| IGNPAR;	/* ignore (discard) parity errors */
	termios.c_oflag = 0;		/* Raw output */
	termios.c_cflag = CS8		/* 8 bits */
			| CSTOPB	/* send 2 stop bits */
			| CREAD	/* enable receiver */
			| CLOCAL;	/* ignore modem status lines */
	termios.c_lflag = 0;		/* Raw mode */
	memset(termios.c_cc, _POSIX_VDISABLE, NCCS);
	termios.c_cc[VMIN] = 0;
	termios.c_cc[VTIME] = 1;
	if (tcsetattr(fd, TCSADRAIN, &termios) < 0) {
		setclean();
		fprintf(stderr, "Setting tty modes: ");
		perror(tty_name);
		exit(1);
	}
#if defined(__APPLE__)
	if (non_standard_baud && fd != 0)
	{
		speed_t osx_speed = (speed_t)speed;
		if (ioctl(fd, IOSSIOSPEED, &osx_speed) < 0)	//IOSSIOSPEED must be used only after tcsetattr
		{
			setclean();
			fprintf(stderr, "Setting non-standard baud: ");
			perror(tty_name);
			exit(1);
		}
	}
#endif
	return orig;
}

void
setclean()
{
	/* Reset modes and exit */
	tcsetattr(0, TCSADRAIN, &tio_stdin);
	fcntl(0, F_SETFL, 0);
	puts("\n");
}
