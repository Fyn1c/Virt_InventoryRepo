# Virt_InventoryRepo

### О чем проект
это приложение для складского учета товаров. 
на склад можно добавлять новый товар, перемещать или списывать существующий
есть таблицы: всех товаров, журнал всех дейстивий


### ЛОКАЛЬНАЯ СБОРКА ПРОЕКТА

скачиваем docker для дальнейших действий
docker к тому же запускаем 
```
sudo apt update && sudo apt install -y docker.io
sudo service docker start
```

выдаем права текущему пользователю на запуск docker без sudo 
```
sudo usermod -aG docker $USER
newgrp docker
```

при первом запуске программы(далее пропускаем)
```
docker build -t virt-inventory-k8s .
```

далее выполните(если вы обычный пользователь)
```
docker run -d --privileged -p 30000:30000 --name virt-inventory virt-inventory-k8s:latest hub
```

для запуска через локальные контейнеры
```
docker run -d --privileged -p 30000:30000 --name virt-inventory virt-inventory-k8s:latest
```

обновить один из микросервисов локально(на примере backend):
```
docker exec -it virt-inventory ./reload.sh backend
```

обновить один из микросервисов с помощью удаленного образа(на примере backend):
```
docker exec -it virt-inventory ./reload.sh backend hub
```



Приложение запустится на http://localhost:30000/

В случае, если нужно всё остановить
```
docker stop virt-inventory
```
