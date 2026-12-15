#pragma once

#include "student.hpp"
#include <pqxx/pqxx>
#include <string>
#include <vector>

struct DbConfig {
    std::string host;
    std::string port;
    std::string dbname;
    std::string user;
    std::string password;
};

class Database {
public:
    explicit Database(const DbConfig& config);
    static DbConfig loadFromEnv();

    bool addStudent(const Student& student);
    std::vector<Student> listStudents();
    bool updateStudent(int id, const std::string& name, const std::string& surname,
                       const std::string& department, const std::string& email);
    bool deleteStudent(int id);

private:
    std::string conn_str_;
};