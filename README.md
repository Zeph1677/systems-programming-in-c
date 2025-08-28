# CSSE2310 Assignment 4 - Face Detection & Replacement Server/Client

## Overview

This project implements a TCP server (`uqfacedetect`) and client (`uqfaceclient`) for face detection and replacement in images using OpenCV. The server supports multiple concurrent clients and provides statistics reporting via SIGHUP.

- **uqfaceclient**: Sends image detection/replacement requests to the server and saves the response.
- **uqfacedetect**: Multi-threaded server that processes requests, detects faces, and optionally replaces faces in images.

## Build Instructions

Run the following command in the project root directory:

```sh
make
```

This will build both `uqfaceclient` and `uqfacedetect`.

## Usage

### Start the Server

```sh
./uqfacedetect connectionlimit maxsize [portnumber]
```

Example:

```sh
./uqfacedetect 5 10000000 2310
```

### Run the Client

```sh
./uqfaceclient port [--detectfile filename] [--output filename] [--replacefile filename]
```

Examples:

```sh
./uqfaceclient 2310 --detectfile input.jpg --output result.jpg
./uqfaceclient 2310 --detectfile input.jpg --replacefile face.png --output result.jpg
```

### Parameters

- `connectionlimit`: Maximum simultaneous client connections (0 for unlimited).
- `maxsize`: Maximum image size in bytes (0 for 2^32-1).
- `portnumber`: Port to listen on (optional, ephemeral if omitted).
- `port`: Server port or service name for client connection.

## Dependencies

- **OpenCV 3.4.6** (server only)
- **gcc** (recommended environment: moss.labs.eait.uq.edu.au)

## Protocol

Client and server communicate using a custom binary protocol. See `spec.txt` for details.

## Additional Notes

- All protocol logic is implemented in `protocol.c/h`.
- Ensure correct image paths and port numbers.
- For full specification and error handling, refer to `spec.txt`.

## Contact

For questions, please contact course staff or refer to the course discussion forum.
