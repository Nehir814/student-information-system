#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

CREATED_NETWORK=false
CREATED_VOLUME=false
CREATED_DB_CONTAINER=false
CREATED_APP_CONTAINER=false
STARTED_EXISTING_DB=false

cleanup_on_error() {
    local exit_code=$?

    if [ "${exit_code}" -ne 0 ]; then
        echo "[ERROR] start.sh failed with exit code ${exit_code}." >&2
        echo "[INFO] Cleaning up newly created resources..." >&2

        if [ "${CREATED_APP_CONTAINER}" = "true" ]; then
            docker rm -f "${APP_CONTAINER_NAME}" >/dev/null 2>&1 || true
        fi

        if [ "${CREATED_DB_CONTAINER}" = "true" ]; then
            docker rm -f "${DB_CONTAINER_NAME}" >/dev/null 2>&1 || true
        fi

        if [ "${STARTED_EXISTING_DB}" = "true" ]; then
            docker stop "${DB_CONTAINER_NAME}" >/dev/null 2>&1 || true
        fi

        if [ "${CREATED_NETWORK}" = "true" ]; then
            docker network rm "${DOCKER_NETWORK_NAME}" >/dev/null 2>&1 || true
        fi

        if [ "${CREATED_VOLUME}" = "true" ]; then
            docker volume rm "${DB_VOLUME_NAME}" >/dev/null 2>&1 || true
        fi

        echo "[INFO] Cleanup attempt completed." >&2
    fi

    return "${exit_code}"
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

DB_HOST="${DB_HOST:-student-db}"
DB_PORT="${DB_PORT:-5432}"
DB_NAME="${DB_NAME:-student_db}"
DB_USER="${DB_USER:-student_user}"
DB_PASSWORD="${DB_PASSWORD:?DB_PASSWORD must be configured}"
DB_CONTAINER_NAME="${DB_CONTAINER_NAME:-student-db}"
APP_CONTAINER_NAME="${APP_CONTAINER_NAME:-sis-app}"
DOCKER_NETWORK_NAME="${DOCKER_NETWORK_NAME:-student-network}"
DB_VOLUME_NAME="${DB_VOLUME_NAME:-student-db-data}"
POSTGRES_IMAGE="${POSTGRES_IMAGE:-postgres:latest}"
if [ "${POSTGRES_IMAGE}" = "postgres:16" ] || [ "${POSTGRES_IMAGE}" = "postgres:17" ]; then
    POSTGRES_VOLUME_TARGET="${POSTGRES_VOLUME_TARGET:-/var/lib/postgresql/data}"
else
    POSTGRES_VOLUME_TARGET="${POSTGRES_VOLUME_TARGET:-/var/lib/postgresql}"
fi
DOCKERHUB_USERNAME="${DOCKERHUB_USERNAME:-nehirokutur}"
DOCKERHUB_REPO="${DOCKERHUB_REPO:-sis-project-app}"
IMAGE_TAG="${IMAGE_TAG:-v1.0}"

APP_IMAGE_TAGGED="${DOCKERHUB_USERNAME}/${DOCKERHUB_REPO}:${IMAGE_TAG}"
APP_IMAGE_LATEST="${DOCKERHUB_USERNAME}/${DOCKERHUB_REPO}:latest"

docker info >/dev/null

echo "[INFO] Ensuring Docker network '${DOCKER_NETWORK_NAME}' exists..."
if ! docker network inspect "${DOCKER_NETWORK_NAME}" >/dev/null 2>&1; then
    docker network create "${DOCKER_NETWORK_NAME}" >/dev/null
    CREATED_NETWORK=true
fi

echo "[INFO] Ensuring Docker volume '${DB_VOLUME_NAME}' exists..."
if ! docker volume inspect "${DB_VOLUME_NAME}" >/dev/null 2>&1; then
    docker volume create "${DB_VOLUME_NAME}" >/dev/null
    CREATED_VOLUME=true
fi

echo "[INFO] Ensuring PostgreSQL container '${DB_CONTAINER_NAME}' is running..."
if docker container inspect "${DB_CONTAINER_NAME}" >/dev/null 2>&1; then
    if [ "$(docker inspect -f '{{.State.Running}}' "${DB_CONTAINER_NAME}")" != "true" ]; then
        docker start "${DB_CONTAINER_NAME}" >/dev/null
        STARTED_EXISTING_DB=true
    fi
else
    CREATED_DB_CONTAINER=true

    docker run -d \
        --name "${DB_CONTAINER_NAME}" \
        --network "${DOCKER_NETWORK_NAME}" \
        -e POSTGRES_USER="${DB_USER}" \
        -e POSTGRES_PASSWORD="${DB_PASSWORD}" \
        -e POSTGRES_DB="${DB_NAME}" \
        -p "${DB_PORT}:5432" \
        -v "${DB_VOLUME_NAME}:${POSTGRES_VOLUME_TARGET}" \
        --restart unless-stopped \
        "${POSTGRES_IMAGE}" >/dev/null
fi

echo "[INFO] Waiting for PostgreSQL ('${DB_CONTAINER_NAME}') to accept connections..."

RETRIES=30
COUNT=0

until docker exec "${DB_CONTAINER_NAME}" pg_isready -U "${DB_USER}" -d "${DB_NAME}" >/dev/null 2>&1; do
    COUNT=$((COUNT + 1))

    if [ "${COUNT}" -ge "${RETRIES}" ]; then
        echo "[ERROR] PostgreSQL did not become ready in time." >&2
        exit 1
    fi

    sleep 2
done

echo "[INFO] PostgreSQL is ready."

echo "[INFO] Initializing database schema..."
docker exec -i -e PGPASSWORD="${DB_PASSWORD}" "${DB_CONTAINER_NAME}" \
    psql -U "${DB_USER}" -d "${DB_NAME}" -v ON_ERROR_STOP=1 \
    < "${PROJECT_ROOT}/sql/01_init_students.sql"

if [ -f "${PROJECT_ROOT}/CMakeLists.txt" ] && grep -q "add_executable" "${PROJECT_ROOT}/CMakeLists.txt"; then
    echo "[INFO] Building C++ application image '${APP_IMAGE_TAGGED}'..."

    (cd "${PROJECT_ROOT}" && docker build -t "${APP_IMAGE_TAGGED}" -t "${APP_IMAGE_LATEST}" .)

    echo "[INFO] Ensuring application container '${APP_CONTAINER_NAME}' is running..."

    if docker container inspect "${APP_CONTAINER_NAME}" >/dev/null 2>&1; then
        docker rm -f "${APP_CONTAINER_NAME}" >/dev/null
    fi

    CREATED_APP_CONTAINER=true

    docker run -d \
        --name "${APP_CONTAINER_NAME}" \
        --network "${DOCKER_NETWORK_NAME}" \
        -e DB_HOST="${DB_HOST}" \
        -e DB_PORT="${DB_PORT}" \
        -e DB_NAME="${DB_NAME}" \
        -e DB_USER="${DB_USER}" \
        -e DB_PASSWORD="${DB_PASSWORD}" \
        --restart unless-stopped \
        --entrypoint tail \
        "${APP_IMAGE_TAGGED}" -f /dev/null >/dev/null

    echo "[INFO] Application container '${APP_CONTAINER_NAME}' is running."
else
    echo "[ERROR] C++ application source is missing." >&2
    exit 1
fi
