# Systems Programming in C

This repository contains CSSE2310 assignment work organised by assignment number.  
The recommended reading and exploration order is **A1 -> A2 -> A3 -> A4**.

## Assignment Roadmap (A1 to A4)

### A1 - Expression Evaluator

Directory: [CSSE2310-shell/](CSSE2310-shell/)

Main program:
- `uqexpr` - command-line expression evaluator with variables and assignment-style commands.

Start here for:
- parsing and expression evaluation basics
- command-line driven program structure

More details: [CSSE2310-shell/README.md](CSSE2310-shell/README.md)

Build inside the folder:

```sh
make
```

### A2 - Network/Bomb Analysis Materials

Directory: [CSSE2310-network/](CSSE2310-network/)

This folder contains assignment notes and supporting files for network/debugging style tasks, including:
- assignment overview and notes
- specification document and helper fragments

Start here for:
- specification-driven analysis
- low-level debugging and protocol reasoning

More details:
- [CSSE2310-network/README.md](CSSE2310-network/README.md)
- [CSSE2310-network/A2 spec.txt](CSSE2310-network/A2%20spec.txt)

### A3 - Parallel Programming

Directory: [CSSE2310-parallel/](CSSE2310-parallel/)

Main program:
- `uqparallel` - parallel processing assignment implementation.

Start here for:
- process/thread-oriented program design
- coordination and task distribution

Build inside the folder:

```sh
make
```

### A4 - Face Detection Client/Server

Directory: [CSSE2310-face-detection/](CSSE2310-face-detection/)

Main programs:
- `uqfaceclient` - sends detect/replace requests
- `uqfacedetect` - multi-threaded TCP server for image processing

Shared protocol implementation:
- `protocol.c`
- `protocol.h`

Start here for:
- multi-threaded server implementation
- client/server protocol integration

More details: [CSSE2310-face-detection/README.md](CSSE2310-face-detection/README.md)

Build inside the folder:

```sh
make
```

## Repository Notes

- Each assignment is self-contained and should be built/tested in its own directory.
- There is currently no single root-level build target.
- Folders such as previous versions and sample solutions are kept for reference.
