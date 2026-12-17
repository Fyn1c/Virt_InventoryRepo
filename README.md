# Virt Inventory

Веб-приложение для складского учёта. Позволяет вести список товаров, отслеживать остатки, выполнять приход, списание и перемещение товаров, а также просматривать историю операций.

![Журнал операций](resources/journal.png)

![Карточка товара](resources/card.png)

## Содержание

- [Архитектура](#архитектура)
- [Поддерживаемые платформы](#поддерживаемые-платформы)
- [Требования](#требования)
- [Подготовка проекта](#подготовка-проекта)
- [Сборка основного контейнера](#сборка-основного-контейнера)
- [Запуск](#запуск)
- [Проверка состояния](#проверка-состояния)
- [Обновление микросервисов](#обновление-микросервисов)
- [Остановка и повторный запуск](#остановка-и-повторный-запуск)
- [Устранение неполадок](#устранение-неполадок)
- [CI и публикация Docker-образов](#ci-и-публикация-docker-образов)

## Архитектура

Проект запускается в Docker-контейнере с Docker-in-Docker. Внутри него Minikube поднимает локальный Kubernetes-кластер, в котором работают три сервиса:

| Сервис | Назначение | Порт внутри кластера |
|---|---|---:|
| `frontend` | Веб-интерфейс на Nginx | `80` |
| `backend` | HTTP API на C++ | `8080` |
| `database` | PostgreSQL | `5432` |

Frontend обращается к backend через Kubernetes Service. Backend обращается к PostgreSQL через `database-service`.

Внешний доступ к приложению организован через `kubectl port-forward`: порт `30000` основного Docker-контейнера перенаправляется на frontend Service.

```text
Браузер
  |
  | http://localhost:30000
  v
Основной Docker-контейнер (Docker-in-Docker)
  |
  +-- Minikube / Kubernetes
        |
        +-- frontend (Nginx :80)
        |      |
        |      +---- backend-service (:8080)
        |                    |
        |                    +---- database-service (:5432)
        |
        +-- backend (C++ API :8080)
        |
        +-- database (PostgreSQL :5432)
```

## Поддерживаемые платформы

Docker-образы микросервисов публикуются для двух Linux-платформ:

- `linux/amd64` — компьютеры Intel и AMD;
- `linux/arm64` — компьютеры ARM, включая Apple Silicon.

Для каждой платформы используется один и тот же тег образа, например `fyn1c/backend-container:latest`. Docker/containerd выбирает подходящий вариант автоматически — отдельные Kubernetes-манифесты для AMD64 и ARM64 не нужны.

## Требования

На компьютере, где запускается проект, должны быть установлены:

1. Docker Engine или Docker Desktop с поддержкой Linux-контейнеров.
2. Docker CLI и Docker Buildx (`docker buildx version` должен выполняться без ошибки).
3. Git.

Дополнительно:

- **Windows:** рекомендуется WSL2 с Ubuntu. Команды из этой инструкции выполняйте в терминале Ubuntu/WSL, а не в PowerShell. Docker должен быть доступен из WSL (`docker info` выполняется успешно).
- **Linux:** установленный и запущенный Docker Engine.
- **macOS:** Docker Desktop с Linux-контейнерами.

Minikube и `kubectl` устанавливаются внутрь основного Docker-образа. Отдельно устанавливать их на хостовую систему не требуется.

Для первого запуска нужен доступ к Docker Hub и к источникам загрузки системных образов Minikube/Kubernetes. Последующие запуски могут использовать уже загруженные образы и локальный кеш.

## Подготовка проекта

Склонируйте репозиторий и перейдите в его каталог:

```bash
git clone https://github.com/Fyn1c/Virt_InventoryRepo.git
cd Virt_InventoryRepo
```

Создайте файл конфигурации базы данных:

```bash
cp secret.env.example secret.env
```

Откройте `secret.env` и задайте пароль PostgreSQL в `DB_PASSWORD`:

```dotenv
DB_HOST=database-service
DB_PORT=5432
DB_NAME=postgres
DB_USER=postgres
DB_PASSWORD=your_password
```

Значение `DB_PASSWORD` замените на собственный пароль. Остальные параметры должны совпадать с приведёнными выше, если вы отдельно не меняли конфигурацию базы.

Файл `secret.env` игнорируется Git и не должен попадать в коммиты. Не публикуйте его содержимое.

## Сборка основного контейнера

Основной Docker-образ содержит Docker-in-Docker, Minikube, `kubectl` и скрипт запуска проекта. Версии инструментов зафиксированы в корневом `Dockerfile`:

- Minikube `v1.39.0`;
- kubectl `v1.37.4`.

Соберите образ для архитектуры текущего Docker Engine:

```bash
docker buildx build --load -t virt-inventory-k8s:latest .
```

Проверить архитектуру собранного образа можно командой:

```bash
docker image inspect virt-inventory-k8s:latest --format '{{.Os}}/{{.Architecture}}'
```

Команда должна показать `linux/amd64` или `linux/arm64` в зависимости от платформы компьютера.


## Запуск

Перед запуском убедитесь, что создан `secret.env` и собран образ `virt-inventory-k8s:latest`.

Есть два режима запуска.

### Режим `hub` — использовать образы из Docker Hub

Рекомендуемый вариант для обычного запуска. Kubernetes использует опубликованные образы `fyn1c/database-container`, `fyn1c/backend-container` и `fyn1c/frontend-container`.

```bash
docker run -d --privileged -p 30000:30000 --name virt-inventory virt-inventory-k8s:latest hub
```

### Режим `local` — собрать микросервисы из локальных файлов

В этом режиме основной контейнер собирает три образа из каталогов `database/`, `backend/` и `frontend/`, затем загружает их в Minikube.

```bash
docker run -d --privileged -p 30000:30000 --name virt-inventory virt-inventory-k8s:latest local
```

Если последний аргумент не указан, используется режим `local`.

**Важно:** режим `local` не является полностью офлайн-режимом. При первой сборке могут понадобиться загрузки базовых Docker-образов, пакетов Ubuntu, npm-зависимостей и системных образов Minikube/Kubernetes. Режим `hub` также требует доступа к Docker Hub, если нужные образы ещё не загружены в кластер.

После запуска убедитесь, что все три Pod имеют статус Running и готовы к работе:
```
docker exec virt-inventory kubectl get pods
```

А после откройте в браузере:

<http://localhost:30000>

Первый запуск может занять больше времени, поскольку Minikube должен создать кластер и загрузить необходимые образы. Дождитесь готовности Pod'ов перед проверкой приложения.

## Проверка состояния

Посмотреть журнал запуска основного контейнера:

```bash
docker logs -f virt-inventory
```

Посмотреть Pod'ы Kubernetes:

```bash
docker exec -it virt-inventory kubectl get pods -o wide
```

Посмотреть Deployment:

```bash
docker exec -it virt-inventory kubectl get deployments
```

Посмотреть Services:

```bash
docker exec -it virt-inventory kubectl get services
```

Посмотреть логи backend:

```bash
docker exec -it virt-inventory kubectl logs -l app=backend --tail=100
```

Посмотреть логи frontend:

```bash
docker exec -it virt-inventory kubectl logs -l app=frontend --tail=100
```

Посмотреть логи базы данных:

```bash
docker exec -it virt-inventory kubectl logs -l app=database --tail=100
```

## Обновление микросервисов

В репозитории есть `reload.sh`. Он обновляет один сервис, загружает его образ и перезапускает соответствующий Kubernetes Deployment.

Формат команды:

```bash
docker exec -it virt-inventory ./reload.sh <service> [local|hub]
```

Допустимые сервисы: `backend`, `frontend`, `database`.

Собрать обновлённый образ из локальных файлов и применить его:

```bash
docker exec -it virt-inventory ./reload.sh backend local
```

Загрузить обновлённый образ из Docker Hub и применить его:

```bash
docker exec -it virt-inventory ./reload.sh backend hub
```

Вместо `backend` можно указать `frontend` или `database`.

Скрипт ожидает завершения rollout не более 60 секунд. Если обновление не завершилось, проверьте Pod и его логи командами из раздела [Проверка состояния](#проверка-состояния).

## Остановка и повторный запуск

Остановить основной контейнер:

```bash
docker stop virt-inventory
```

Запустить уже созданный контейнер снова:

```bash
docker start virt-inventory
```

Перезапустить контейнер:

```bash
docker restart virt-inventory
```

Посмотреть его логи:

```bash
docker logs -f virt-inventory
```

Удалить контейнер:

```bash
docker rm -f virt-inventory
```

При удалении и повторном создании основного контейнера создаётся новое окружение Docker-in-Docker/Minikube. Не удаляйте контейнер, если хотите продолжить работу с тем же запущенным окружением.

## Устранение неполадок

### Docker не запускается

Проверьте, что Docker Engine/Docker Desktop запущен и доступен:

```bash
docker info
```

### Не удаётся скачать образ (`ErrImagePull` или `ImagePullBackOff`)

Проверьте доступ к Docker Hub и логи Pod'а:

```bash
docker exec -it virt-inventory kubectl describe pod -l app=backend
```

Если проблема возникает при первом запуске Minikube, проверьте доступность источников загрузки системных образов Kubernetes и сетевых компонентов.

### Pod долго находится в `Pending` или не становится `Ready`

Посмотрите состояние Pod'ов и события:

```bash
docker exec -it virt-inventory kubectl get pods -o wide

docker exec -it virt-inventory kubectl get events --sort-by=.metadata.creationTimestamp
```

### Страница не открывается на `localhost:30000`

Проверьте логи основного контейнера и состояние frontend:

```bash
docker logs --tail=200 virt-inventory

docker exec -it virt-inventory kubectl get pods -l app=frontend
```

Убедитесь, что frontend Pod находится в состоянии `Running` и `Ready`, а основной контейнер запущен с публикацией порта `-p 30000:30000`.

## CI и публикация Docker-образов

GitHub Actions запускает workflow из `.github/workflows/docker-publish.yml` при `push` в ветку `main` и при создании Pull Request в `main`.

Workflow состоит из двух этапов:

1. **Run tests** — сборка backend, C++-тесты и API-тесты с PostgreSQL.
2. **Build and push** — после успешных тестов при push в `main` собирает и публикует три Docker-образа в Docker Hub.

Каждый из трёх образов публикуется для `linux/amd64` и `linux/arm64`:

- `fyn1c/database-container:latest`;
- `fyn1c/backend-container:latest`;
- `fyn1c/frontend-container:latest`.

Для multi-platform сборки используются Docker Buildx и QEMU. Docker Hub хранит общий multi-platform manifest под тегом `latest`; Docker автоматически выбирает подходящую архитектуру при загрузке образа.

Посмотреть историю CI можно на странице [GitHub Actions](https://github.com/Fyn1c/Virt_InventoryRepo/actions).
