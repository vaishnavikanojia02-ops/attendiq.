# AttendIQ — Student Attendance Analyzer

A small full-stack attendance dashboard. The backend is written in C and uses the Cesanta Mongoose **C web-server library**. The frontend is plain HTML, CSS and JavaScript.

## Run locally on macOS / Linux

1. Install Xcode Command Line Tools (macOS) or GCC (Linux).
2. Download `mongoose.c` and `mongoose.h` from the official Cesanta Mongoose 7.13 release into this project folder:
   https://github.com/cesanta/mongoose/tree/7.13
3. Build: `make`
4. Run: `./server`
5. Open: http://localhost:8000

The website files are in `public/`. Student data is saved to `attendance.txt` in the project folder.

## Run with Docker

The included Dockerfile downloads the pinned Mongoose 7.13 source during the image build, compiles the C server, and starts it. The server reads the hosting platform's `PORT` environment variable (default 8000).

## Features

- Dashboard, student list, mark attendance, smart advisor and ranking
- Five subjects, 60 classes per subject
- Add and remove students
- Data saved to `attendance.txt`

## Important demo limitation

The app uses a local text file for storage. On hosting platforms with ephemeral filesystems, data can be lost when the service restarts or redeploys unless a persistent disk is configured. Do not enter sensitive or real student information in a public demo.
