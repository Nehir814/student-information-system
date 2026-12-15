
#include "database.hpp"
#include "logger.hpp"

#include <pqxx/pqxx>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("Test failed: " + message);
    }
}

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

    require(threw_empty_cfg, "Empty database configuration");

    DbConfig cfg{"localhost", "5432", "student_db", "student_user", "test-only"};
    Database db(cfg);

    bool threw_bad_id = false;

    try {
        db.addStudent(Student{0, "Ali", "Yilmaz", "CSE", "ali@school.edu"});
    } catch (const std::invalid_argument&) {
        threw_bad_id = true;
    }

    require(threw_bad_id, "Invalid student ID");

    bool threw_bad_email = false;

    try {
        db.addStudent(Student{1001, "Ali", "Yilmaz", "CSE", "invalid-email"});
    } catch (const std::invalid_argument&) {
        threw_bad_email = true;
    }

    require(threw_bad_email, "Invalid email");

    bool threw_empty_name = false;

    try {
        db.addStudent(Student{1001, "   ", "Yilmaz", "CSE", "ali@school.edu"});
    } catch (const std::invalid_argument&) {
        threw_empty_name = true;
    }

    require(threw_empty_name, "Empty student name");

    bool threw_delete_id = false;

    try {
        db.deleteStudent(-5);
    } catch (const std::invalid_argument&) {
        threw_delete_id = true;
    }

    require(threw_delete_id, "Invalid delete ID");

    Logger::log(
        LogLevel::INFO,
        "Validation and config unit tests passed."
    );
}

void testDbCrudIntegrationIfAvailable() {
    if (!hasEnv("RUN_DB_INTEGRATION_TESTS")) {
        Logger::log(
            LogLevel::INFO,
            "Skipping DB integration tests."
        );
        return;
    }

    Database db(Database::loadFromEnv());

    const int test_id = 99001;
    const int second_id = 99002;

    // Clean up records from previous test runs.
    db.deleteStudent(test_id);
    db.deleteStudent(second_id);

    try {
        // TEST 1: Add student
        require(
            db.addStudent(Student{
                test_id,
                "Test",
                "Student",
                "CSE",
                "test.student99001@school.edu"
            }),
            "Add student"
        );

        // TEST 2: List student
        bool found = false;

        for (const auto& s : db.listStudents()) {
            if (s.id == test_id &&
                s.email == "test.student99001@school.edu") {
                found = true;
            }
        }

        require(found, "List added student");

        // TEST 3: Duplicate ID
        bool duplicate_id_rejected = false;

        try {
            db.addStudent(Student{
                test_id,
                "Duplicate",
                "Student",
                "CSE",
                "duplicate.id@school.edu"
            });
        } catch (const pqxx::unique_violation&) {
            duplicate_id_rejected = true;
        }

        require(
            duplicate_id_rejected,
            "Duplicate ID must be rejected"
        );

        // TEST 4: Duplicate email
        bool duplicate_email_rejected = false;

        try {
            db.addStudent(Student{
                second_id,
                "Duplicate",
                "Email",
                "CSE",
                "test.student99001@school.edu"
            });
        } catch (const pqxx::unique_violation&) {
            duplicate_email_rejected = true;
        }

        require(
            duplicate_email_rejected,
            "Duplicate email must be rejected"
        );

        // TEST 5: Verify failed insert did not change records
        int original_count = 0;
        bool unexpected_student = false;

        for (const auto& s : db.listStudents()) {
            if (s.id == test_id) {
                ++original_count;

                require(
                    s.name == "Test" &&
                    s.surname == "Student" &&
                    s.department == "CSE" &&
                    s.email == "test.student99001@school.edu",
                    "Original student must remain unchanged"
                );
            }

            if (s.id == second_id) {
                unexpected_student = true;
            }
        }

        require(original_count == 1, "Original student count");
        require(!unexpected_student, "Failed insert rollback");

        // TEST 6: Update student
        require(
            db.updateStudent(
                test_id,
                "",
                "",
                "EE",
                "updated.student99001@school.edu"
            ),
            "Update student"
        );

        bool updated_ok = false;

        for (const auto& s : db.listStudents()) {
            if (s.id == test_id &&
                s.name == "Test" &&
                s.surname == "Student" &&
                s.department == "EE" &&
                s.email == "updated.student99001@school.edu") {
                updated_ok = true;
            }
        }

        require(updated_ok, "Verify updated student");

        // Create a second student for rollback testing.
        require(
            db.addStudent(Student{
                second_id,
                "Second",
                "Student",
                "CSE",
                "test.student99002@school.edu"
            }),
            "Add second student"
        );

        // TEST 7: Failed update and transaction rollback
        bool update_rejected = false;

        try {
            db.updateStudent(
                test_id,
                "Changed",
                "",
                "ME",
                "test.student99002@school.edu"
            );
        } catch (const pqxx::unique_violation&) {
            update_rejected = true;
        }

        require(update_rejected, "Duplicate email update");

        bool rollback_ok = false;

        for (const auto& s : db.listStudents()) {
            if (s.id == test_id &&
                s.name == "Test" &&
                s.surname == "Student" &&
                s.department == "EE" &&
                s.email == "updated.student99001@school.edu") {
                rollback_ok = true;
            }
        }

        require(rollback_ok, "Failed update rollback");

        // TEST 8: Delete students
        require(db.deleteStudent(test_id), "Delete student");
        require(db.deleteStudent(second_id), "Delete second student");

        // TEST 9: Verify deleted students are absent
        for (const auto& s : db.listStudents()) {
            require(
                s.id != test_id && s.id != second_id,
                "Deleted students must not exist"
            );
        }

        // TEST 10: Delete non-existing student
        require(
            !db.deleteStudent(test_id),
            "Delete non-existing student"
        );

        // TEST 11: Update non-existing student
        require(
            !db.updateStudent(test_id, "Test", "", "", ""),
            "Update non-existing student"
        );

    } catch (...) {
        // Attempt cleanup if a test fails.
        try {
            db.deleteStudent(test_id);
            db.deleteStudent(second_id);
        } catch (...) {
            // Preserve the original test failure.
        }

        throw;
    }

    Logger::log(
        LogLevel::INFO,
        "Database CRUD, duplicate constraint and rollback tests passed."
    );
}

} // namespace

int main() {
    try {
        testValidationAndConfig();
        testDbCrudIntegrationIfAvailable();

        std::cout << "All enabled tests passed.\n";
        return 0;

    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
