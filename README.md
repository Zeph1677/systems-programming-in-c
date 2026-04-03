# Systems Programming in C

This repository collects several CSSE2310 C programming projects. Each subdirectory is self-contained and includes its own source files, assignment notes, and build instructions.

## Repository Layout

- [CSSE2310-face-detection/](CSSE2310-face-detection/) - Assignment 4 client/server project for image face detection and replacement.
- [CSSE2310-shell/](CSSE2310-shell/) - Assignment 1 expression evaluator (`uqexpr`).
- [CSSE2310-network/](CSSE2310-network/) - Assignment 2 notes, specification material, and related source fragments.

## Projects

### CSSE2310-face-detection

This project builds two programs:

- `uqfaceclient` - sends detection or replacement requests to the server
- `uqfacedetect` - multi-threaded TCP server that processes image requests

Shared protocol code lives in `protocol.c` and `protocol.h`. Project-specific details are in [CSSE2310-face-detection/README.md](CSSE2310-face-detection/README.md).

Build it from that directory with:

```sh
make
```

### CSSE2310-shell

This project contains `uqexpr`, a command-line expression evaluator that supports variables, loopable values, and assignment-style commands.

Project details are documented in [CSSE2310-shell/README.md](CSSE2310-shell/README.md).

Build it from that directory with:

```sh
make
```

### CSSE2310-network

This directory contains assignment 2 notes and supporting files used for debugging a supplied bomb-style program. The assignment overview is in [CSSE2310-network/README.md](CSSE2310-network/README.md), with the original specification material in [CSSE2310-network/A2 spec.txt](CSSE2310-network/A2%20spec.txt).

## Working With the Repository

Each subproject should be built and tested independently inside its own directory. If you are looking for implementation details, start with that subproject's README first.

## Notes

- The repository does not currently have a single root-level build target.
- Some folders include previous versions or sample solutions for reference only.
- Keep new work within the existing per-project layout so each assignment stays easy to build and review.
Read
