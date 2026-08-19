# Pulse Library

**Pulse Library** is a modern C++ desktop library management system built with Qt 6 and SQLite. It is designed for small libraries, schools, reading rooms, and personal collections that need a fast, attractive, local-first tool for managing books, members, and circulation.

The interface uses a dark command-center aesthetic with vivid purple, cyan, orange, and pink accents. The application stores data in a local SQLite database, so there is no server to install and no network connection required after compilation.

## Features

| Area | Included functionality |
|---|---|
| Dashboard | Collection totals, available copies, active members, current loans, overdue count, and recent movement |
| Books | Add, edit, remove, search, ISBN, author, category, publication year, total copies, and available copies |
| Members | Add, edit, remove, search, membership tiers, contact details, and active-loan counts |
| Circulation | Issue books, choose due dates, return books, search active loans, and automatically highlight overdue items |
| Database | SQLite schema creation, foreign keys, indexes, transactions, seed demo data, and local persistence |
| Build | CMake project using standard C++17 and Qt 6 Widgets/SQL |

## Tech stack

- **C++17**
- **Qt 6 Widgets** for the desktop graphical interface
- **Qt SQL + SQLite** for persistent local storage
- **CMake 3.21+** for cross-platform builds

## Project structure

```text
pulse-library/
├── CMakeLists.txt
├── README.md
├── .gitignore
└── src/
    ├── main.cpp
    ├── database.h
    ├── database.cpp
    ├── mainwindow.h
    └── mainwindow.cpp
```

## Build on Ubuntu/Debian

Install the compiler, CMake, and Qt development packages:

```bash
sudo apt update
sudo apt install build-essential cmake qt6-base-dev qt6-base-dev-tools libqt6sql6-sqlite
```

Configure and build from the project root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

Run the application:

```bash
./build/PulseLibrary
```

## Build on Windows

Install Qt 6 with the **Qt Widgets** and **Qt SQL** modules, install CMake and a C++ compiler such as MinGW or Visual Studio, then run the project through Qt Creator or configure it from a Developer PowerShell:

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\PulseLibrary.exe
```

When deploying the executable, include the Qt platform plugin and the SQLite SQL driver using `windeployqt` from your Qt installation.

## Build on macOS

Install Qt 6 and CMake using Homebrew, then configure and build:

```bash
brew install qt cmake
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build -j$(sysctl -n hw.ncpu)
./build/PulseLibrary
```

## Database behavior

On first launch, Pulse Library creates the database file in the operating system's application data directory. The schema is created automatically, and the first run inserts a small demo collection and sample members so the interface is immediately usable.

The database contains three core tables:

| Table | Purpose |
|---|---|
| `books` | Book identity, metadata, total copies, and available copies |
| `members` | Member identity, contact details, membership tier, and join date |
| `loans` | Issue date, due date, return date, status, and book/member relationships |

The application uses SQLite transactions when issuing and returning books. This keeps the loan record and the book's available-copy count synchronized.

## Push to GitHub

Create a new empty repository on GitHub, then run the following commands from the project root:

```bash
git init
git add .
git commit -m "Initial Pulse Library desktop application"
git branch -M main
git remote add origin https://github.com/YOUR_USERNAME/pulse-library.git
git push -u origin main
```

Replace `YOUR_USERNAME` and the repository name with your own GitHub details.

## Suggested extensions

The foundation is ready for future enhancements such as authentication, fine calculation, CSV export, barcode scanning, reservation queues, cover images, PDF reports, and a multi-user server-backed database.

## License

This project is provided as a learning and portfolio starter. Add a license file that matches how you plan to distribute it.
