**Multithreaded Music Streaming Server**

This server is designed to stream MP3 music files to clients over TCP connections. It is implemented in a multithreaded manner to handle multiple simultaneous streams efficiently.

**Usage:**
```
$ gcc serverQ1_cs21b045_cs21b077.c -pthread -o serverQ1_cs21b045_cs21b077
$ ./serverQ1_cs21b045_cs21b077 <port> <mp3_directory> <max_streams>
```

- `<port>`: The port number at which the server will listen for incoming connections.
- `<mp3_directory>`: The root directory containing the MP3 music files.
- `<max_streams>`: The maximum number of simultaneous streams the server can support.

**Features:**
- Multithreaded architecture: Each incoming connection is handled in its own thread to allow for concurrent streaming.
- Display of client information: The server's console displays the IP address of connected clients along with the requested song name and number of active users.
- Scalability: The server can handle multiple clients simultaneously, up to the specified maximum number of streams can be tested by invoking sleep.