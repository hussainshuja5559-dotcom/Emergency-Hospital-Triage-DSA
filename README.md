# Emergency Hospital Triage & Patient Management System

DSA semester project based on the supplied proposal.

## Project structure
- `frontend/`: HTML, CSS and JavaScript dashboard.
- `backend/server.cpp`: C++17 HTTP API and hospital workflow.
- `database/schema.sql`: SQLite schema reference.
- `main.cpp`: Original standalone C++ console DSA implementation (keep this file in repository root).

## Backend setup (Windows)
Requirements: Git, CMake 3.20+, and a C++17 compiler such as MinGW-w64 or Visual Studio Build Tools. Internet is required on the first CMake configure because CMake downloads cpp-httplib and SQLite source.

From the repository root:
```bash
cmake -S . -B build
cmake --build build --config Release
```
Run the executable:
- MinGW/Linux: `./build/hospital_api`
- Visual Studio: `build/Release/hospital_api.exe`

The API listens at `http://localhost:8080` and creates `hospital.db` in its working directory.

## Run the frontend
After starting the C++ backend, open `frontend/index.html` in a browser. If the browser blocks local-file API requests, serve the frontend folder with a local static server, e.g.:
```bash
python -m http.server 5500 --directory frontend
```
Then open `http://localhost:5500`. The backend must remain running.

## API endpoints
- `GET /api/health`
- `GET /api/patients/emergency`
- `GET /api/patients/opd`
- `GET /api/patients/ward`
- `POST /api/patients` (form fields: name, age, diagnosis, type, severity)
- `POST /api/call-next`
- `POST /api/admit` (id, bed)
- `POST /api/note` (id, note)
- `POST /api/undo`
- `POST /api/discharge` (id)

## GitHub Pages limitation
GitHub Pages hosts static frontend files only. It cannot run this C++ server or SQLite database. The website on Pages will not be connected to the backend; to demonstrate the full-stack app, run the C++ API on your computer or deploy it to a separate C++-capable server and configure the frontend API URL accordingly.

## Important
This is an educational demonstration only. Do not enter real patient information or use it for clinical decisions. Add authentication, authorization, HTTPS, backups and production security before any real deployment.
