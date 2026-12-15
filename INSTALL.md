# Installation Guide

This document explains how to install, configure, build, and run the Student Information System using Docker and custom Bash scripts.

## 1. Prerequisites

Make sure the following tools are installed:

- Git
- Docker Engine or Docker Desktop
- Bash
- Git Bash for Windows users

Docker must be running before executing the orchestration scripts.

Verify the installation:

```bash
git --version
docker --version
docker info
```

## 2. Clone the Repository

```bash
git clone https://github.com/Nehir814/student-information-system.git
cd student-information-system
git checkout develop
```

## 3. Environment Configuration

Create a local environment configuration file using the provided template.

### Linux and macOS

```bash
cp .env.example .env
```

### Windows PowerShell

```powershell
Copy-Item .env.example .env
```

Review the configuration values in `.env` before starting the system.

The configuration includes database connection settings, Docker resource names, and Docker Hub image settings.

Do not commit private credentials or the local `.env` file to GitHub.

The provided default configuration is intended for local development and demonstration purposes.

## 4. Start the System

### Linux and macOS

```bash
bash scripts/start.sh
```

### Windows PowerShell

Make sure Docker Desktop is running and Git Bash is installed.

Disable automatic MSYS path conversion for the current PowerShell session:

```powershell
$env:MSYS_NO_PATHCONV = "1"
```

Run the startup script:

```powershell
& "C:\Program Files\Git\bin\bash.exe" scripts/start.sh
```

Adjust the Git Bash executable path if Git is installed in a different location.

The startup script automatically:

1. Creates the Docker bridge network.
2. Creates the persistent database volume.
3. Starts the PostgreSQL container.
4. Waits until PostgreSQL is ready.
5. Initializes the database schema.
6. Builds the application image.
7. Starts the application container.

Docker Compose is not required.

## 5. Verify the Installation

Check the running containers:

```bash
docker ps
```

The default container names are:

- `student-db`
- `sis-app`

Check the PostgreSQL connection:

```bash
docker exec student-db pg_isready
```

Display the application help menu:

```bash
docker exec sis-app sis --help
```

List student records:

```bash
docker exec sis-app sis list
```

A newly initialized database should contain no student records.

## 6. Container Lifecycle Management

### Linux and macOS

```bash
bash scripts/status.sh
bash scripts/stop.sh
```

### Windows PowerShell

```powershell
$env:MSYS_NO_PATHCONV = "1"
& "C:\Program Files\Git\bin\bash.exe" scripts/status.sh
& "C:\Program Files\Git\bin\bash.exe" scripts/stop.sh
```

The stop script removes the containers and network while preserving the database volume.

Starting the system again restores access to the existing student records.

## 7. Reset the System

**Warning: Resetting permanently deletes the database volume and all stored student records.**

### Linux and macOS

```bash
bash scripts/reset.sh
```

### Windows PowerShell

```powershell
$env:MSYS_NO_PATHCONV = "1"
& "C:\Program Files\Git\bin\bash.exe" scripts/reset.sh
```

Run the startup script again to create a fresh database and application environment.

## 8. Docker Hub Image

The application image is available at:

https://hub.docker.com/r/nehirokutur/sis-project-app

Available tags:

- `latest`
- `v1.0`

Pull the image:

```bash
docker pull nehirokutur/sis-project-app:latest
```

Verify the application executable:

```bash
docker run --rm nehirokutur/sis-project-app:latest --help
```

Database operations require a running PostgreSQL instance and the appropriate database connection configuration.

## 9. Build and Test Verification

For a local source build, install a C++17-compatible compiler, CMake, pkg-config, libpqxx development libraries, and PostgreSQL client development libraries.

Configure and build the project:

```bash
cmake -S . -B build
cmake --build build
```

Run the configured tests:

```bash
ctest --test-dir build --output-on-failure
```

GitHub Actions also provides automated build and test verification.

## 10. Troubleshooting

### Docker is not running

Start Docker Desktop or Docker Engine and verify the connection using:

```bash
docker info
```

### Bash is not available on Windows

Install Git for Windows and execute the scripts using the Git Bash executable from PowerShell.

### Docker paths are incorrectly converted on Windows

Set the following environment variable before running the Bash scripts:

```powershell
$env:MSYS_NO_PATHCONV = "1"
```

### PostgreSQL connection fails

Check the database container status, Docker network, and environment configuration.

```bash
docker ps -a
docker logs student-db
docker network inspect student-network
```

### Bash script permission or line-ending errors

Ensure the shell scripts use LF line endings.

On Linux or macOS, restore executable permissions if necessary:

```bash
chmod +x scripts/*.sh
```

### PostgreSQL port is already in use

Check whether another application or container is using the configured host port before starting the system.

## 11. Next Steps

After successful installation, see [MANUAL.md](MANUAL.md) for detailed application usage and student management commands.

For a project overview, see [README.md](README.md).
## PostgreSQL Version and Upgrade Notes

The default configuration uses the official `postgres:latest` Docker image.

Fresh installations should use the updated `.env.example` configuration.

For existing PostgreSQL 16 installations, retain the existing image version and data volume until a proper database migration has been completed.

Do not directly attach an existing PostgreSQL 16 data volume to PostgreSQL 19.

The reset script permanently deletes the configured database volume. Back up important data before using it.