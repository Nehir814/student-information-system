CREATE TABLE IF NOT EXISTS students (
    id INTEGER PRIMARY KEY CHECK (id > 0),
    name VARCHAR(100) NOT NULL CHECK (length(trim(name)) > 0),
    surname VARCHAR(100) NOT NULL CHECK (length(trim(surname)) > 0),
    department VARCHAR(100) NOT NULL CHECK (length(trim(department)) > 0),
    email VARCHAR(255) NOT NULL UNIQUE CHECK (position('@' in email) > 1),
    created_at TIMESTAMP WITH TIME ZONE NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP WITH TIME ZONE NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX IF NOT EXISTS idx_students_department ON students (department);