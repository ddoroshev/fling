# fling

Fast and simple file and directory transfer over network.

## Overview

`fling` is a lightweight command-line tool for transferring files and directories between machines over TCP. It focuses on simplicity and speed, with a progress bar, preserved file permissions, and end-to-end delivery confirmation.

## Features

- **Files and directories**: Send single files or entire directory trees recursively
- **Simple CLI**: Two commands - `serve` and `send`
- **Fast transfers**: Large socket buffers and `TCP_NODELAY` for near-line-speed LAN transfers
- **Concurrent clients**: Non-blocking `poll()`-based server handling multiple transfers at once
- **Preserved permissions**: Transfers file and directory mode bits (`rwxrwxrwx`)
- **Delivery confirmation**: Server sends an ACK after writing all data; incomplete files are removed on error or disconnect
- **Progress tracking**: Real-time progress bar with transfer speed and ETA
- **Cross-platform**: Works on Linux and macOS
- **Lightweight**: Single static-linked binary with no external dependencies

## Build and run

```bash
git clone https://github.com/ddoroshev/fling.git
cd fling
make
bin/fling

```

### Requirements

* POSIX-compliant system (Linux, macOS, *BSD)
* C compiler (`gcc` or `clang`) with C11 support
* `make`

## Usage

### Receiving (server mode)

Incoming files and directories are written to the current working directory.

```bash
# Start server on default port (54321)
fling serve

# Start server on custom port
fling serve 8080
```

### Sending

```bash
# Send a file to host on default port
fling send myfile.txt 192.168.1.100

# Send a directory recursively
fling send ./mydir 192.168.1.100

# Send to a custom port
fling send myfile.txt 192.168.1.100 8080
```

#### Examples

On the receiving machine:

```
$ fling serve
Listening on 0.0.0.0:54321...
Accepted connection from client of 192.168.1.42:51234
Accepting file: name document.pdf, size 16085155...
File document.pdf received successfully
```

On the sending machine:

```
$ fling send document.pdf 192.168.1.100
Sending document.pdf
[########################################] 100% (15.34 MB / 15.34 MB) 245.67 MB/s
Done in 0.06 seconds (245.67 MB/s avg)
```

## Building and Testing

```bash
# Build release binary
make

# Build debug binary with AddressSanitizer and UBSan
make debug

# Generate basic test fixtures and run test suite
make test-data-basic
make testrun

# Run test suite with sanitizers enabled
make testrun-debug

# Generate large fixtures (up to 10 GB) and run slow tests
make test-data-slow
make testrun-slow

# Clean build artifacts
make clean
```

## Performance

`fling` is optimized for speed and achieves near-line-speed transfers on local networks:

* ~900 MB/s on localhost
* ~110 MB/s on gigabit LAN

## Security

* **Path traversal protection**: Rejects absolute paths, `.`/`..` segments, empty path components, and embedded NUL bytes
* **Permission sanitization**: Strips `SUID`, `SGID`, and sticky bits (`mode & 0777`) on both sender and receiver
* **No symlink following**: Rejects symlinks passed directly and skips them when traversing directories
* **Strict size enforcement**: Reads only the declared byte count and deletes partial files if a transfer is interrupted

## Limitations

* No encryption (intended for trusted local networks)
* No resume capability for interrupted transfers
* Symlinks and special files (FIFOs, devices, sockets) are not supported
* Existing files with the same name on the receiver are overwritten without prompting
* IPv4 only

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
