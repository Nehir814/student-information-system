#include "database.hpp"
#include "logger.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <stdexcept>

namespace {

std::string getEnvOrDefault(const char* key, const std::string& fallback) {
    const char* val = std::getenv(key);
    if (val != nullptr && *val != '\0') {
        return std::string(val);
    }
    return fallback;
}

std::string trim(const std::string& s) {
    const auto start = std::find_if_not(s.begin(), s.end(), [](unsigned char c) {
        return std::isspace(c) != 0;
    });
    const auto end = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c) {
        return std::isspace(c) != 0;
    }).base();
    if (start >= end) {
        return "";
    }
    return std::string(start, end);
}

bool isValidEmail(const std::string& email) {
    const std::string trimmed = trim(email);
    const auto at_pos = trimmed.find('@');
    if (at_pos == std::string::npos || at_pos == 0) {
        return false;
    }
    const auto dot_pos = trimmed.find('.', at_pos);
    return dot_pos != std::string::npos && dot_pos > at_pos + 1 && dot_pos + 1 < trimmed.size();
}

void validateStudent(const Student& s) {
    if (s.id <= 0) {
        throw std::invalid_argument("Student ID must be a positive integer.");
    }
    if (trim(s.name).empty()) {
        throw std::invalid_argument("Student name cannot be empty.");
    }
    if (trim(s.surname).empty()) {
        throw std::invalid_argument("Student surname cannot be empty.");
    }
    if (trim(s.department).empty()) {
        throw std::invalid_argument("Student department cannot be empty.");
    }
    if (!isValidEmail(s.email)) {
        throw std::invalid_argument("Invalid student email format.");
    }
}

} // namespace

Database::Database(const DbConfig& config) {
    if (config.host.empty() || config.port.empty() || config.dbname.empty() || config.user.empty()) {
        throw std::invalid_argument("Database configuration fields cannot be empty.");
    }
    conn_str_ = "host=" + config.host +
                " port=" + config.port +
                " dbname=" + config.dbname +
                " user=" + config.user +
                " password=" + config.password;
}

DbConfig Database::loadFromEnv() {
    DbConfig cfg;
    cfg.host = getEnvOrDefault("DB_HOST", "student-db");
    cfg.port = getEnvOrDefault("DB_PORT", "5432");
    cfg.dbname = getEnvOrDefault("DB_NAME", "student_db");
    cfg.user = getEnvOrDefault("DB_USER", "student_user");
    cfg.password = getEnvOrDefault("DB_PASSWORD", "StudentDev2026!");
    return cfg;
}

bool Database::addStudent(const Student& student) {
    validateStudent(student);
    try {
        pqxx::connection conn(conn_str_);
        pqxx::work txn(conn);
        txn.exec_params(
            "INSERT INTO students (id, name, surname, department, email) "
            "VALUES ($1, $2, $3, $4, $5)",
            student.id,
            trim(student.name),
            trim(student.surname),
            trim(student.department),
            trim(student.email)
        );
        txn.commit();
        Logger::log(LogLevel::INFO, "Added student with ID " + std::to_string(student.id));
        return true;
    } catch (const std::exception& ex) {
        Logger::log(LogLevel::ERROR, std::string("addStudent failed: ") + ex.what());
        throw;
    }
}

std::vector<Student> Database::listStudents() {
    try {
        pqxx::connection conn(conn_str_);
        pqxx::nontransaction ntxn(conn);
        const pqxx::result res = ntxn.exec(
            "SELECT id, name, surname, department, email FROM students ORDER BY id ASC"
        );
        std::vector<Student> students;
        students.reserve(res.size());
        for (const auto& row : res) {
            Student s;
            s.id = row["id"].as<int>();
            s.name = row["name"].as<std::string>();
            s.surname = row["surname"].as<std::string>();
            s.department = row["department"].as<std::string>();
            s.email = row["email"].as<std::string>();
            students.push_back(std::move(s));
        }
        Logger::log(LogLevel::INFO, "Listed " + std::to_string(students.size()) + " student(s).");
        return students;
    } catch (const std::exception& ex) {
        Logger::log(LogLevel::ERROR, std::string("listStudents failed: ") + ex.what());
        throw;
    }
}

bool Database::updateStudent(int id, const std::string& name, const std::string& surname,
                           const std::string& department, const std::string& email) {
    if (id <= 0) {
        throw std::invalid_argument("Student ID must be a positive integer.");
    }
    try {
        pqxx::connection conn(conn_str_);
        pqxx::work txn(conn);
        const pqxx::result existing = txn.exec_params(
            "SELECT id, name, surname, department, email FROM students WHERE id = $1",
            id
        );
        if (existing.empty()) {
            txn.abort();
            Logger::log(LogLevel::WARN, "Student not found for update, ID " + std::to_string(id));
            return false;
        }

        Student updated;
        updated.id = id;
        updated.name = trim(name).empty() ? existing[0]["name"].as<std::string>() : trim(name);
        updated.surname = trim(surname).empty() ? existing[0]["surname"].as<std::string>() : trim(surname);
        updated.department = trim(department).empty() ? existing[0]["department"].as<std::string>() : trim(department);
        updated.email = trim(email).empty() ? existing[0]["email"].as<std::string>() : trim(email);

        validateStudent(updated);

        txn.exec_params(
            "UPDATE students SET name = $1, surname = $2, department = $3, email = $4, "
            "updated_at = CURRENT_TIMESTAMP WHERE id = $5",
            updated.name,
            updated.surname,
            updated.department,
            updated.email,
            id
        );
        txn.commit();
        Logger::log(LogLevel::INFO, "Updated student with ID " + std::to_string(id));
        return true;
    } catch (const std::exception& ex) {
        Logger::log(LogLevel::ERROR, std::string("updateStudent failed: ") + ex.what());
        throw;
    }
}

bool Database::deleteStudent(int id) {
    if (id <= 0) {
        throw std::invalid_argument("Student ID must be a positive integer.");
    }
    try {
        pqxx::connection conn(conn_str_);
        pqxx::work txn(conn);
        const pqxx::result res = txn.exec_params(
            "DELETE FROM students WHERE id = $1 RETURNING id",
            id
        );
        if (res.empty()) {
            txn.abort();
            Logger::log(LogLevel::WARN, "Student not found for delete, ID " + std::to_string(id));
            return false;
        }
        txn.commit();
        Logger::log(LogLevel::INFO, "Deleted student with ID " + std::to_string(id));
        return true;
    } catch (const std::exception& ex) {
        Logger::log(LogLevel::ERROR, std::string("deleteStudent failed: ") + ex.what());
        throw;
    }
}