#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

cleanup_on_error() {
    local exit_code=$?
    if [ "${exit_code}" -ne 0 ]; then
        echo "[ERROR] push.sh failed with exit code ${exit_code}." >&2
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

DOCKERHUB_USERNAME="${DOCKERHUB_USERNAME:-nehirokutur}"
DOCKERHUB_REPO="${DOCKERHUB_REPO:-sis-project-app}"
IMAGE_TAG="${IMAGE_TAG:-v1.0}"

APP_IMAGE_TAGGED="${DOCKERHUB_USERNAME}/${DOCKERHUB_REPO}:${IMAGE_TAG}"
APP_IMAGE_LATEST="${DOCKERHUB_USERNAME}/${DOCKERHUB_REPO}:latest"

echo "[INFO] Building current application image..."
(cd "${PROJECT_ROOT}" && docker build -t "${APP_IMAGE_TAGGED}" -t "${APP_IMAGE_LATEST}" .)

echo "[INFO] Pushing '${APP_IMAGE_TAGGED}' to Docker Hub..."
docker push "${APP_IMAGE_TAGGED}"

echo "[INFO] Pushing '${APP_IMAGE_LATEST}' to Docker Hub..."
docker push "${APP_IMAGE_LATEST}"

echo "[INFO] push.sh completed successfully."