#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

cleanup_on_error() {
    local exit_code=$?
    if [ "${exit_code}" -ne 0 ]; then
        echo "[ERROR] stop.sh failed with exit code ${exit_code}." >&2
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

for cname in "${APP_CONTAINER_NAME}" "${DB_CONTAINER_NAME}"; do
    if docker container inspect "${cname}" >/dev/null 2>&1; then
        echo "[INFO] Stopping and removing container '${cname}'..."
        docker rm -f "${cname}" >/dev/null
    else
        echo "[INFO] Container '${cname}' not found, skipping."
    fi
done

if docker network inspect "${DOCKER_NETWORK_NAME}" >/dev/null 2>&1; then
    echo "[INFO] Removing Docker network '${DOCKER_NETWORK_NAME}'..."
    docker network rm "${DOCKER_NETWORK_NAME}" >/dev/null
else
    echo "[INFO] Docker network '${DOCKER_NETWORK_NAME}' not found, skipping."
fi

echo "[INFO] stop.sh completed."