**HTTP Server with GET and POST Support**

This server supports HTTP GET and POST requests along with common mime-types such as text (HTML, CSS, JavaScript) and images (JPEG, JPG, PNG). It serves static web pages and handles POST requests for character, word, and sentence counting.

**Usage:**
```
$ gcc serverQ2_cs21b045_cs21b077.c -pthread -o http_server
$ ./httpserver <port> <root_directory>
```

- `<port>`: The port number at which the server will listen for incoming HTTP requests.
- `<root_directory>`: The root directory containing the files to be served. If a requested HTML resource is not available, the server serves the `404.html` page. By default, `index.html` is served if no webpage is specified in the request.

**Features:**
- Multithreaded implementation: The server is capable of handling multiple HTTP requests concurrently.
- Error handling: Serves `404.html` if a requested resource is not found.
- Error handling of recursive call from `404.html` :Differentiates `404.jpg` requests from other requests using referrals on http header. Referrals are present only for recursive requests.
- POST request support: Implements character, word, and sentence counting for supplied text on index.html.