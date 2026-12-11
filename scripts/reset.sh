#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

cleanup_on_error() {
    local exit_code=$?
    if [ "${exit_code}" -ne 0 ]; then
        echo "[ERROR] reset.sh failed with exit code ${exit_code}." >&2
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

DB_VOLUME_NAME="${DB_VOLUME_NAME:-student-db-data}"

"${SCRIPT_DIR}/stop.sh"

if docker volume inspect "${DB_VOLUME_NAME}" >/dev/null 2>&1; then
    echo "[INFO] Removing Docker volume '${DB_VOLUME_NAME}'..."
    docker volume rm "${DB_VOLUME_NAME}" >/dev/null
else
    echo "[INFO] Docker volume '${DB_VOLUME_NAME}' not found, skipping."
fi

echo "[INFO] reset.sh completed."