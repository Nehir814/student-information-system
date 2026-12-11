# Installation

1. git checkout develop
2. cp .env.example .env
3. ./scripts/start.sh

## Build Verification
Verify CMake build, C++ tests, and PostgreSQL schema initialization before running start.sh.

## Container Lifecycle
Start, inspect, reset, and stop containers via ./scripts/start.sh, status.sh, reset.sh, and stop.sh.
