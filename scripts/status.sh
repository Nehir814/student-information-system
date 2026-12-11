#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

cleanup_on_error() {
    local exit_code=$?
    if [ "${exit_code}" -ne 0 ]; then
        echo "[ERROR] status.sh failed with exit code ${exit_code}." >&2
    fi
}
trap cleanup_on_error EXIT

if [ -f "${PROJECT_ROOT}/.env" ]; then
    set -a
    # shellcheck disable=SC1091
    source "${PROJECT_ROOT}/.env"
    set +a
elif [ -f "${PROJECT_ROOT}/.env.example" ]; then
    set -a
    # shellcheck disable=SC1091
    source "${PROJECT_ROOT}/.env.example"
    set +a
fi

DB_CONTAINER_NAME="${DB_CONTAINER_NAME:-student-db}"
APP_CONTAINER_NAME="${APP_CONTAINER_NAME:-sis-app}"
DOCKER_NETWORK_NAME="${DOCKER_NETWORK_NAME:-student-network}"
DB_VOLUME_NAME="${DB_VOLUME_NAME:-student-db-data}"

echo "=== Containers ==="
docker ps -a --filter "name=^/${DB_CONTAINER_NAME}$" --filter "name=^/${APP_CONTAINER_NAME}$"

echo "=== Network (${DOCKER_NETWORK_NAME}) ==="
if docker network inspect "${DOCKER_NETWORK_NAME}" >/dev/null 2>&1; then
    docker network inspect "${DOCKER_NETWORK_NAME}" --format '{{.Name}} ({{.Driver}})'
else
    echo "Not found: ${DOCKER_NETWORK_NAME}"
fi

echo "=== Volume (${DB_VOLUME_NAME}) ==="
if docker volume inspect "${DB_VOLUME_NAME}" >/dev/null 2>&1; then
    docker volume inspect "${DB_VOLUME_NAME}" --format '{{.Name}} ({{.Driver}})'
else
    echo "Not found: ${DB_VOLUME_NAME}"
fi