#!/bin/bash
set -e

DOCKER_USER="fyn1c"
MODE=${1:-local}

echo "1. Запуск внутреннего Docker-демона"
rm -f /var/run/docker.pid /var/run/docker/containerd/containerd.pid /run/docker/containerd/containerd.pid
dockerd-entrypoint.sh &
until docker info >/dev/null 2>&1; do
    sleep 1
done

echo "2. Запуск Minikube"
# Явно указываем версию K8s и зеркала, чтобы не ловить обрывы с dl.k8s.io / gcr.io
minikube start \
    --driver=docker \
    --force \
    --kubernetes-version=v1.37.4 \
    --image-mirror-country=cn \
    --image-repository=registry.cn-hangzhou.aliyuncs.com/google_containers \
    --binary-mirror=https://registry.cn-hangzhou.aliyuncs.com/google_containers

if [ "$MODE" = "hub" ]; then
    echo "3. Режим Docker Hub: образы будут скачаны напрямую в кластер"
else
    echo "3. Локальный режим: сборка образов"
    docker build -t ${DOCKER_USER}/database-container:latest ./database
    docker build -t ${DOCKER_USER}/backend-container:latest ./backend
    docker build -t ${DOCKER_USER}/frontend-container:latest ./frontend

    minikube image load ${DOCKER_USER}/database-container:latest
    minikube image load ${DOCKER_USER}/backend-container:latest
    minikube image load ${DOCKER_USER}/frontend-container:latest
fi

echo "4. Применение манифестов Kubernetes"
if [ -f secret.env ]; then
    kubectl create secret generic db-secret --from-env-file=secret.env --dry-run=client -o yaml | kubectl apply -f -
else
    echo "WARNING: secret.env not found, skipping secret creation"
fi
kubectl apply -f deployment.yml

echo "5. Ждем готовности подов"
kubectl wait --for=condition=ready pod --all --timeout=120s || true

echo "6. Пробрасывается порт наружу с автопереподключением (http://localhost:30000)"
while true; do
    kubectl port-forward --address 0.0.0.0 service/frontend-service 30000:80 || true
    echo "Туннель прерван (перезапуск пода), переподключение через 2 секунды"
    sleep 2
done