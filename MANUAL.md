# User Manual

## 1. Introduction

The Student Information System (SIS) is a command-line application developed in C++ for managing student records using a PostgreSQL database.

The application supports creating, listing, updating, and deleting student records.

## 2. Getting Started

Before using the application, make sure the application and database containers are running.

Follow the instructions in [INSTALL.md](INSTALL.md) to start the system.

Display the available commands:

```bash
docker exec sis-app sis --help
```

## 3. Student Information

Each student record contains the following fields:

| Field | Description |
|---|---|
| ID | Unique positive integer identifying the student. |
| Name | First name of the student. |
| Surname | Last name of the student. |
| Department | Academic department of the student. |
| Email | Unique email address of the student. |

## 4. Available Commands

| Command | Description |
|---|---|
| `add` | Creates a new student record. |
| `list` | Displays all student records. |
| `update` | Modifies an existing student record. |
| `delete` | Removes a student record. |
| `--help` | Displays available commands and usage information. |

## 5. Adding a Student

Use the `add` command to create a student record.

```bash
docker exec sis-app sis add --id 1001 --name Ali --surname Yilmaz --dept Engineering --email ali@example.com
```

All student information must be provided when creating a record.

The student ID and email address must be unique.

For values containing spaces, use quotation marks:

```bash
docker exec sis-app sis add --id 1002 --name Ayse --surname Demir --dept "Computer Engineering" --email ayse@example.com
```

## 6. Listing Students

Use the following command to display all stored student records:

```bash
docker exec sis-app sis list
```

If the database is empty, no student records will be displayed.

## 7. Updating a Student

Use the `update` command with the ID of an existing student.

Update the department:

```bash
docker exec sis-app sis update --id 1001 --dept SoftwareEngineering
```

Update the email address:

```bash
docker exec sis-app sis update --id 1001 --email ali.updated@example.com
```

Update multiple fields:

```bash
docker exec sis-app sis update --id 1001 --name Ali --surname Yilmaz --dept Engineering --email ali.new@example.com
```

Fields that are not provided remain unchanged.

## 8. Deleting a Student

Use the `delete` command with the student ID:

```bash
docker exec sis-app sis delete --id 1001
```

Verify the result:

```bash
docker exec sis-app sis list
```

**Warning:** Deleting a student permanently removes the corresponding record from the database.

## 9. Input Validation and Error Handling

The application validates user input and handles invalid operations.

Examples of invalid operations include:

- Providing a zero or negative student ID.
- Providing an invalid email address.
- Providing empty required student fields.
- Creating a record with a duplicate student ID.
- Creating a record with a duplicate email address.
- Updating a student with an email address already in use.
- Attempting to update or delete a nonexistent student.
- Providing unknown commands or incomplete arguments.

### Invalid Student ID

```bash
docker exec sis-app sis add --id -1 --name Test --surname Student --dept Engineering --email test@example.com
```

### Invalid Email Address

```bash
docker exec sis-app sis add --id 1003 --name Test --surname Student --dept Engineering --email invalidemail
```

### Duplicate Student ID

Assuming student ID 1001 already exists:

```bash
docker exec sis-app sis add --id 1001 --name Test --surname Student --dept Engineering --email another@example.com
```

### Transaction Management

Database write operations use transactions to maintain data integrity.

- Successful operations are committed.
- Failed operations are rolled back.
- Duplicate IDs and email addresses are rejected by PostgreSQL constraints.
- Existing records remain unchanged after failed insert or update operations.

### Exit Codes

- `0`: Successful operation.
- `1`: Invalid input or unsuccessful operation.

The application displays error messages and logging information when an operation cannot be completed.

## 10. Logging

The application provides logging messages to help users understand operation results.

- INFO: General information and successful operations.
- WARN: Warnings about operations that could not be completed as requested.
- ERROR: Invalid input or operation failures.

Review the terminal output after executing commands.

PostgreSQL container logs can be inspected using:

```bash
docker logs student-db
```

## 11. Database Persistence

Student records are stored in PostgreSQL using a persistent Docker volume.

Stopping and restarting the system does not delete stored student records.

The default database volume is named `student-db-data`.

## 12. System Management

The project provides custom Bash scripts for managing the Docker environment.

| Script | Purpose |
|---|---|
| `start.sh` | Starts the system and initializes the database. |
| `status.sh` | Displays container, network, and volume information. |
| `stop.sh` | Stops the system while preserving database records. |
| `reset.sh` | Removes the system resources and stored database records. |
| `push.sh` | Builds and publishes application images to Docker Hub. |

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

**Warning:** The reset script permanently deletes all student records. Use it only when you intend to remove all stored data.