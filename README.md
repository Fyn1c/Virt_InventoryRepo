# Virt_InventoryRepo

### О чем проект
это приложение для складского учета товаров.
![журнал](./resources/journal.png)
на склад можно добавлять новый товар, перемещать, искать или списывать существующий
есть карточка товара, где описана история взаимодействия с ним
![карточка](./resources/card.png)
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

при первом запуске программы(далее пропускаем) или пересобрать Docker-образ
```
docker build -t virt-inventory-k8s .
```

Запустить с прежними параметрами
```
docker start virt-inventory
```

Перезапустить с прежними параметрами
```
docker restart virt-inventory
```

Изменить параметры запуска
```
docker rm -f virt-inventory
docker build -t virt-inventory-k8s .
```
далее команды ниже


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

посмотреть логи внутри контейнера
```
docker logs -f virt-inventory
```


Приложение запустится на http://localhost:30000/

В случае, если нужно всё остановить
```
docker stop virt-inventory
```
