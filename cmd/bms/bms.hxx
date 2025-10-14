/*
 *	Broadcast message server (using named pipes)
 */

class BroadcasterC
{
	int		ifd;		// Inbound messages
	int		ofd;		// Outbound messages
	char*		inbound_name;
	short		ReceiveFrom(int fd, short& size, void*& buf);
	int		StartServer(char*);

public:
			BroadcasterC(char* start_server_cmd);
			~BroadcasterC();
	void		Send(short msg, short size, void* buf);
	short		Receive(short& size, void*& buf);
	int		InboundFile();	// File descriptor of inbound messages
};

inline	int	BroadcasterC::InboundFile() { return ifd; }

#define		OutBoundPipeName	"/tmp/bms.outbound"
#define		InBoundPipeName		"/tmp/bms.inXXXXXX"

#define	BMS_ERROR	0
#define	BMS_HELLO	1
#define	BMS_BYE		2
#define	BMS_USER	256		/* User messages start here */
