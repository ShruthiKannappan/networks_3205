**Multithreaded Chatroom Server**

This server facilitates communication between multiple clients in a chatroom environment over TCP sockets. It supports the addition and removal of clients, sending messages to all clients, and handling client commands such as listing users and exiting the chatroom.

**Usage:**
```
$ gcc serverQ3_cs21b045_cs21b077.c -pthread -o TCP_chat_server
$ ./TCP_chat_server <port> <max_clients> <timeout_seconds>
```

- `<port>`: The port number at which the server will listen for incoming connections.
- `<max_clients>`: The maximum number of clients the server can support.
- `<timeout_seconds>`: The duration of inactivity after which a client will be automatically disconnected.

**Features:**
- Multithreaded design: Handles each client connection in its own read thread for concurrent communication with the client, and a write thread to make broadcasts concurrent.
- Consistent Design: Used pthread locks for ensuring consistency across multiple threads and to prevent datarace.
- Timeout Implementation: implemented using poll() from poll.h C library to check for inactive sockets and remove them from the chat room.
- Welcome messages: Sends welcome messages to newly connected clients and notifies all clients when a new client joins or leaves the chatroom.
- Client commands: Supports `\list` command to list all currently logged-in users and `\bye` command to disconnect a client and remove them from the chatroom.
- Automatic timeout: Disconnects inactive clients after a specified period of inactivity.