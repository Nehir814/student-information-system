# Student Information System

A containerized command-line Student Information System developed in C++ as a System Programming term project. The application uses PostgreSQL for persistent data storage and custom Bash scripts for Docker container orchestration without Docker Compose.

## Features

- Add, list, update, and delete student records.
- PostgreSQL database integration.
- Transaction management.
- Input validation and error handling.
- Application logging.
- Persistent database storage using Docker volumes.
- Automated database schema initialization.
- Custom Bash scripts for container lifecycle management.
- Automated build and testing with GitHub Actions.
- Docker image distribution through Docker Hub.

## Technologies

- C++17
- PostgreSQL 16
- libpqxx
- CMake
- Docker
- Bash
- Git and GitHub
- GitHub Actions

## System Architecture

The system consists of two Docker containers:

- `sis-app`: Runs the C++ command-line application.
- `student-db`: Runs the PostgreSQL database.

Both containers communicate through the `student-network` Docker bridge network. Database records are stored in the `student-db-data` Docker volume.

## Repository Structure

```text
student-information-system/
├── .github/
│   └── workflows/
│       └── ci.yml
├── include/
│   ├── database.hpp
│   ├── logger.hpp
│   └── student.hpp
├── src/
│   ├── database.cpp
│   ├── logger.cpp
│   └── main.cpp
├── scripts/
│   ├── start.sh
│   ├── stop.sh
│   ├── status.sh
│   ├── reset.sh
│   └── push.sh
├── sql/
│   └── 01_init_students.sql
├── tests/
│   └── test_main.cpp
├── .dockerignore
├── .env.example
├── .gitattributes
├── .gitignore
├── CMakeLists.txt
├── Dockerfile
├── INSTALL.md
├── MANUAL.md
├── README.md
└── LICENSE
```

### Directory Overview

| Directory / File | Description |
|---|---|
| `include/` | C++ header files and data structures. |
| `src/` | Application source code, database operations, and logging. |
| `scripts/` | Bash scripts for Docker container lifecycle management. |
| `sql/` | PostgreSQL database schema initialization. |
| `tests/` | Automated unit and database integration tests. |
| `.github/workflows/` | GitHub Actions CI configuration. |
| `CMakeLists.txt` | Application build and test configuration. |
| `Dockerfile` | Docker image build configuration. |
| `.env.example` | Environment variable configuration template. |
| `README.md` | Project overview and quick start guide. |
| `INSTALL.md` | Detailed installation and configuration guide. |
| `MANUAL.md` | Application usage and user manual. |


## Quick Start

Clone the repository:

```bash
git clone https://github.com/Nehir814/student-information-system.git
cd student-information-system
```

Start the system:

```bash
bash scripts/start.sh
```

Check the system status:

```bash
bash scripts/status.sh
```

Display the application help menu:

```bash
docker exec sis-app sis --help
```

For detailed installation instructions, see [INSTALL.md](INSTALL.md).

## Usage Examples

### Add a student

```bash
docker exec sis-app sis add --id 1001 --name Ali --surname Yilmaz --dept Engineering --email ali@example.com
```

### List students

```bash
docker exec sis-app sis list
```

### Update a student

```bash
docker exec sis-app sis update --id 1001 --dept ComputerEngineering
```

### Delete a student

```bash
docker exec sis-app sis delete --id 1001
```

For detailed usage instructions, see [MANUAL.md](MANUAL.md).

## Bash Scripts

| Script | Description |
|---|---|
| `start.sh` | Creates the required Docker resources, initializes the database, builds the application image, and starts the containers. |
| `status.sh` | Displays container, network, and volume information. |
| `stop.sh` | Removes the containers and network while preserving database data. |
| `reset.sh` | Removes the containers, network, and database volume. |
| `push.sh` | Builds the current application image and publishes it to Docker Hub. |

**Warning:** Running `reset.sh` permanently deletes stored database records.

## Environment Variables

The application and orchestration scripts use environment variables for configuration.

- `DB_HOST`
- `DB_PORT`
- `DB_NAME`
- `DB_USER`
- `DB_PASSWORD`
- `DOCKERHUB_USERNAME`
- `DOCKERHUB_REPO`
- `IMAGE_TAG`

See `.env.example` for configuration examples.

## Docker Hub

Repository: https://hub.docker.com/r/nehirokutur/sis-project-app

Available image tags:

- `latest`
- `v1.0`

Pull the application image:

```bash
docker pull nehirokutur/sis-project-app:latest
```

Display the help menu:

```bash
docker run --rm nehirokutur/sis-project-app:latest --help
```

## Testing and Continuous Integration

The project uses CTest and GitHub Actions for automated build and test verification.

The CI pipeline runs on Ubuntu 24.04 with a PostgreSQL 16 service container.

### Unit Tests

- Database configuration validation.
- Invalid student ID handling.
- Invalid email format handling.
- Empty student field validation.

### Database Integration Tests

- Student creation, listing, updating, and deletion.
- Duplicate student ID handling.
- Duplicate email handling.
- Duplicate email update prevention.
- Transaction rollback and data integrity verification.
- Updating and deleting nonexistent students.
- Verification of student removal after deletion.

### CI Pipeline

The automated GitHub Actions workflow performs the following steps:

1. Checkout the repository.
2. Install required dependencies.
3. Configure CMake.
4. Build the C++17 application.
5. Initialize the PostgreSQL database.
6. Run unit tests.
7. Run database integration tests.

The CI workflow has successfully completed on the develop branch, including unit tests and PostgreSQL integration tests.

- Unit tests: Passed
- PostgreSQL integration tests: Passed
- Failed CTest tests: 0
- Test pass rate: 100%

### Local Docker Verification

The following operations have also been validated in the local Docker environment:

- Student CRUD operations.
- Invalid input handling.
- Database connectivity.
- Container startup and shutdown.
- Data persistence after container recreation.
- Database reset and fresh initialization.
- Docker Hub image publishing and pulling.

## Documentation

- [Installation Guide](INSTALL.md)
- [User Manual](MANUAL.md)

## License

See the [LICENSE](LICENSE) file for license information.
## PostgreSQL Version Compatibility

The default database image is `postgres:latest`, as required by the project specification.

The latest image available during final validation was PostgreSQL 19.0.

### Validation Results

- PostgreSQL initialization: Passed
- CRUD operations: Passed
- Database connectivity: Passed
- Persistent storage after stop and restart: Passed
- Reset and resource cleanup: Passed

The default volume mount for PostgreSQL 18 and newer is `/var/lib/postgresql`. PostgreSQL 16 and 17 configurations use `/var/lib/postgresql/data`.

Existing PostgreSQL data volumes must not be reused directly across incompatible major versions. Back up and migrate existing data before upgrading, or configure a separate volume for a fresh installation.

The `latest` tag may change over time. Compatibility was verified with PostgreSQL 19.0 during final development.