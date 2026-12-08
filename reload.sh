#!/bin/bash
set -e

DOCKER_USER="fyn1c"
SERVICE=$1
MODE=${2:-local} 

if [ -z "$SERVICE" ]; then
  echo "Использование: ./reload.sh [backend|frontend|database] [local|hub]"
  exit 1
fi

IMAGE="${DOCKER_USER}/${SERVICE}-container:latest"

if [ "$MODE" = "hub" ]; then
  echo "1. Скачивается свежий образ $IMAGE с Docker Hub"
  minikube ssh "docker pull $IMAGE"
else
  echo "1. Пересобирается образ $IMAGE локально"
  docker build -t $IMAGE ./${SERVICE}
  minikube image load $IMAGE
fi

echo "2. Перезапускается под в Kubernetes"
kubectl rollout restart deployment/${SERVICE}-deployment

echo "3. Ждем завершения обновления (макс. 60 сек)"
if ! kubectl rollout status deployment/${SERVICE}-deployment --timeout=60s; then
  echo "Ошибка: под не успел подняться за 60 секунд! Проверьте логи:"
  echo "kubectl logs -l app=${SERVICE}"
  exit 1
fi