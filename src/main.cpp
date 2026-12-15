#include "database.hpp"
#include "logger.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void printUsage() {
    std::cout
        << "Student Information System CLI (sis)\n"
        << "Usage:\n"
        << "  sis add --id <int> --name <str> --surname <str> --dept <str> --email <str>\n"
        << "  sis list\n"
        << "  sis update --id <int> [--name <str>] [--surname <str>] [--dept <str>] [--email <str>]\n"
        << "  sis delete --id <int>\n"
        << "  sis --help\n";
}

int parsePositiveInt(const std::string& value, const std::string& flag) {
    if (value.empty()) {
        throw std::invalid_argument("Missing value for " + flag);
    }
    std::size_t idx = 0;
    const int parsed = std::stoi(value, &idx);
    if (idx != value.size() || parsed <= 0) {
        throw std::invalid_argument("Invalid positive integer for " + flag + ": " + value);
    }
    return parsed;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            printUsage();
            return 1;
        }

        const std::string command = argv[1];
        if (command == "--help" || command == "-h" || command == "help") {
            printUsage();
            return 0;
        }

        const DbConfig config = Database::loadFromEnv();
        Database db(config);

        if (command == "add") {
            Student student;
            bool has_id = false;
            for (int i = 2; i < argc; ++i) {
                const std::string arg = argv[i];
                if (arg == "--id" && i + 1 < argc) {
                    student.id = parsePositiveInt(argv[++i], "--id");
                    has_id = true;
                } else if (arg == "--name" && i + 1 < argc) {
                    student.name = argv[++i];
                } else if (arg == "--surname" && i + 1 < argc) {
                    student.surname = argv[++i];
                } else if ((arg == "--dept" || arg == "--department") && i + 1 < argc) {
                    student.department = argv[++i];
                } else if (arg == "--email" && i + 1 < argc) {
                    student.email = argv[++i];
                } else {
                    throw std::invalid_argument("Unknown or incomplete argument for 'add': " + arg);
                }
            }
            if (!has_id) {
                throw std::invalid_argument("'add' requires --id.");
            }
            db.addStudent(student);
            std::cout << "Student added successfully (ID: " << student.id << ").\n";
            return 0;
        }

        if (command == "list") {
            if (argc > 2) {
                throw std::invalid_argument("'list' does not accept positional arguments.");
            }
            const auto students = db.listStudents();
            if (students.empty()) {
                std::cout << "No students found.\n";
                return 0;
            }
            for (const auto& s : students) {
                std::cout << "ID: " << s.id
                          << " | Name: " << s.name << " " << s.surname
                          << " | Dept: " << s.department
                          << " | Email: " << s.email << "\n";
            }
            return 0;
        }

        if (command == "update") {
            int id = 0;
            bool has_id = false;
            std::string name;
            std::string surname;
            std::string department;
            std::string email;

            for (int i = 2; i < argc; ++i) {
                const std::string arg = argv[i];
                if (arg == "--id" && i + 1 < argc) {
                    id = parsePositiveInt(argv[++i], "--id");
                    has_id = true;
                } else if (arg == "--name" && i + 1 < argc) {
                    name = argv[++i];
                } else if (arg == "--surname" && i + 1 < argc) {
                    surname = argv[++i];
                } else if ((arg == "--dept" || arg == "--department") && i + 1 < argc) {
                    department = argv[++i];
                } else if (arg == "--email" && i + 1 < argc) {
                    email = argv[++i];
                } else {
                    throw std::invalid_argument("Unknown or incomplete argument for 'update': " + arg);
                }
            }
            if (!has_id) {
                throw std::invalid_argument("'update' requires --id.");
            }
            if (!db.updateStudent(id, name, surname, department, email)) {
                std::cerr << "Student not found (ID: " << id << ").\n";
                return 1;
            }
            std::cout << "Student updated successfully (ID: " << id << ").\n";
            return 0;
        }

        if (command == "delete") {
            int id = 0;
            bool has_id = false;
            for (int i = 2; i < argc; ++i) {
                const std::string arg = argv[i];
                if (arg == "--id" && i + 1 < argc) {
                    id = parsePositiveInt(argv[++i], "--id");
                    has_id = true;
                } else {
                    throw std::invalid_argument("Unknown or incomplete argument for 'delete': " + arg);
                }
            }
            if (!has_id) {
                throw std::invalid_argument("'delete' requires --id.");
            }
            if (!db.deleteStudent(id)) {
                std::cerr << "Student not found (ID: " << id << ").\n";
                return 1;
            }
            std::cout << "Student deleted successfully (ID: " << id << ").\n";
            return 0;
        }

        throw std::invalid_argument("Unknown command: " + command);
    } catch (const std::exception& ex) {
        Logger::log(LogLevel::ERROR, ex.what());
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}