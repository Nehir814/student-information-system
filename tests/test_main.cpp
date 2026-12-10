#include "database.hpp"
#include "logger.hpp"

#include <cassert>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

bool hasEnv(const char* name) {
    const char* v = std::getenv(name);
    return v != nullptr && *v != '\0';
}

void testValidationAndConfig() {
    bool threw_empty_cfg = false;
    try {
        DbConfig bad{"", "5432", "student_db", "student_user", "pw"};
        Database db(bad);
    } catch (const std::invalid_argument&) {
        threw_empty_cfg = true;
    }
    assert(threw_empty_cfg);

    DbConfig cfg{"localhost", "5432", "student_db", "student_user", "StudentDev2026!"};
    Database db(cfg);

    bool threw_bad_id = false;
    try {
        db.addStudent(Student{0, "Ali", "Yilmaz", "CSE", "ali@school.edu"});
    } catch (const std::invalid_argument&) {
        threw_bad_id = true;
    }
    assert(threw_bad_id);

    bool threw_bad_email = false;
    try {
        db.addStudent(Student{1001, "Ali", "Yilmaz", "CSE", "invalid-email"});
    } catch (const std::invalid_argument&) {
        threw_bad_email = true;
    }
    assert(threw_bad_email);

    bool threw_empty_name = false;
    try {
        db.addStudent(Student{1001, "   ", "Yilmaz", "CSE", "ali@school.edu"});
    } catch (const std::invalid_argument&) {
        threw_empty_name = true;
    }
    assert(threw_empty_name);

    bool threw_delete_id = false;
    try {
        db.deleteStudent(-5);
    } catch (const std::invalid_argument&) {
        threw_delete_id = true;
    }
    assert(threw_delete_id);

    Logger::log(LogLevel::INFO, "Validation and config unit tests passed.");
}

void testDbCrudIntegrationIfAvailable() {
    if (!hasEnv("RUN_DB_INTEGRATION_TESTS")) {
        Logger::log(LogLevel::INFO, "Skipping DB integration tests (RUN_DB_INTEGRATION_TESTS not set).");
        return;
    }

    Database db(Database::loadFromEnv());
    const int test_id = 99001;
    try {
        db.deleteStudent(test_id);
    } catch (...) {
    }

    const bool added = db.addStudent(
        Student{test_id, "Test", "Student", "CSE", "test.student99001@school.edu"}
    );
    assert(added);

    const auto list_after_add = db.listStudents();
    bool found = false;
    for (const auto& s : list_after_add) {
        if (s.id == test_id && s.email == "test.student99001@school.edu") {
            found = true;
            break;
        }
    }
    assert(found);

    const bool updated = db.updateStudent(
        test_id, "", "", "EE", "updated.student99001@school.edu"
    );
    assert(updated);

    const auto list_after_update = db.listStudents();
    bool updated_ok = false;
    for (const auto& s : list_after_update) {
        if (s.id == test_id && s.department == "EE" && s.email == "updated.student99001@school.edu") {
            updated_ok = true;
            break;
        }
    }
    assert(updated_ok);

    const bool deleted = db.deleteStudent(test_id);
    assert(deleted);

    Logger::log(LogLevel::INFO, "Database CRUD integration tests passed.");
}

} // namespace

int main() {
    testValidationAndConfig();
    testDbCrudIntegrationIfAvailable();
    std::cout << "All tests passed.\n";
    return 0;
}