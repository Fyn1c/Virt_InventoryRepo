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
minikube start --driver=docker --force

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
kubectl create secret generic db-secret --from-env-file=secret.env --dry-run=client -o yaml | kubectl apply -f -
kubectl apply -f deployment.yml

echo "5. Ждем готовности подов"
kubectl wait --for=condition=ready pod --all --timeout=10s || true

echo "7. Пробрасывается порт наружу с автопереподключением (http://localhost:30000)"
while true; do
    kubectl port-forward --address 0.0.0.0 service/frontend-service 30000:80 || true
    echo "Туннель прерван (перезапуск пода), переподключение через 2 секунды"
    sleep 2
done
