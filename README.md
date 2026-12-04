# Virt_InventoryRepo

### О чем проект
это приложение для складского учета товаров. 
на склад можно добавлять новый товар, перемещать или списывать существующий
есть таблицы: всех товаров, журнал всех дейстивий


### ЛОКАЛЬНАЯ СБОРКА ПРОЕКТА

скачиваем docker и curl для дальнейших действий
docker к тому же запускаем 
```
sudo apt update && sudo apt install -y docker.io curl
sudo service docker start
```

выдаем права текущему пользователю на запуск docker без sudo 
```
sudo usermod -aG docker $USER
newgrp docker
```

Установка kubectl
```
curl -LO "https://dl.k8s.io/release/$(curl -L -s https://dl.k8s.io/release/stable.txt)/bin/linux/amd64/kubectl"
sudo install -o root -g root -m 0755 kubectl /usr/local/bin/kubectl
rm kubectl
```

Установка minikube(для локального запуска базового кластера)
```
curl -Lo minikube https://storage.googleapis.com/minikube/releases/latest/minikube-linux-amd64 \
  && chmod +x minikube
sudo mkdir -p /usr/local/bin/
sudo install minikube /usr/local/bin/
```

далее выполните 
```
./start.sh
```

Приложение запустится на http://localhost:30000/

В случае, если нужно всё остановить
```
./stop.sh
```
