# HTTP client

`client [-p PORT] [-o FILE | -d DIR] URL`

Build it in this order, and only move on when the step's tests pass. I wrote the usage line, exit codes and header rules from memory of this exercise, so **check them against your PDF**.

## 1. Arguments
Use `getopt`. The default port is 80, and exactly one URL is required.

| Test | Expected |
|---|---|
| `./client` | usage, exit 1 |
| `./client -p abc http://a.com/` | error, exit 1 |
| `./client -o x -d dir http://a.com/` | usage, exit 1 |

## 2. Split the URL
It must start with `http://`. The host ends at the first of `;/?:@=&`, and the rest is the path.

| URL | Host | Path |
|---|---|---|
| `http://a.com/` | `a.com` | `/` |
| `http://a.com/x/y.png` | `a.com` | `/x/y.png` |
| `a.com` | error, exit 1 | |

## 3. Connect and send
Use `getaddrinfo`, `socket`, `connect`, then `fdopen`. Send the request and `fflush`:

```
GET /path HTTP/1.1\r\n
Host: a.com\r\n
Connection: close\r\n
\r\n
```

| Test | Expected |
|---|---|
| `./client -p 1 http://localhost/` | connect error, exit 1 |

## 4. Check the response
Read the status line, then skip the headers up to the empty line (`\r\n`).

| Response | Exit |
|---|---|
| not `HTTP/1.1` or no valid number | 2 |
| status is not 200 | 3 |
| 200 | continue |

## 5. Write the output
Only now open the file, then copy the body with `fread`/`fwrite`, **not** `fgets`/`fputs`, which break on binary files.

| Option | Opens |
|---|---|
| `-d dir`, path `/` | `dir/index.html` |
| `-d dir`, path `/x/` | `dir/index.html` |
| `-d dir`, path `/x/y.png` | `dir/y.png` |
| none | `stdout` |

## 6. Clean up
Close the socket and the file, and free everything, including `freeaddrinfo`.

Start with step 1 only and post it when its three tests pass.