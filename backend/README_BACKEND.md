# Backend: установка и проверка

Скопировать содержимое этого каталога в существующий `backend/` с заменой одноимённых файлов. Dockerfile, SQL, deployment.yml и shell-скрипты не входят в комплект и не меняются.

## Сборка
Из корня проекта: `docker build -t backend-container:latest ./backend`.
Для локальной сборки нужны CMake >= 3.23, C++17, Boost, nlohmann-json и libpq. Из backend: `cmake -S . -B build && cmake --build build`. При vcpkg можно передать `-DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake`.
Переменные: PORT (8080), DB_HOST (localhost), DB_PORT (5432), DB_NAME (postgres), DB_USER (postgres), DB_PASSWORD (admin), STATIC_ROOT (по умолчанию ../frontend/dist относительно рабочей директории).

Для уже запущенного minikube после сборки: `minikube image load backend-container:latest`, `kubectl rollout restart deployment/backend-deployment`, `kubectl rollout status deployment/backend-deployment`. Для прямой проверки API в отдельном терминале: `kubectl port-forward service/backend-service 8080:8080`.

## Проверки
`python3 backend/tests/api_test.py http://localhost:8080` из корня. Использовать тестовую БД: тест создаёт товары и удаляет их в finally, не очищает чужие данные. Проверка пустого журнала требует отдельной пустой БД. Проверить также битый JSON и Content-Type вручную.

## Контракт
Существующие семь маршрутов доступны с /api и без него. Типы и статусы API русские; БД использует in/out/move и on warehouse/given/reserved (последнее значение выбрано для резерва, поскольку SQL не задаёт его). resultStatus сохранён, previousStatus/fromStatus/toStatus добавлены. sort=name|stock (по возрастанию). Ошибки сохраняют code/message/fields. Перемещение без quantity сохраняет прежнее поведение (1).

## Поток данных
React → HTTP/JSON → Boost.Beast → валидация → DbPool/libpq → PostgreSQL → JSON. Четыре рабочих потока, пул четырёх соединений. Списание блокирует строку товара, затем вычисляет SUM приходов минус расходов и записывает операцию. Все операции над товаром используют ту же блокировку. При ошибке ROLLBACK, бизнес-исключение преобразуется в 400 или 404. Карточка читается в одной транзакции REPEATABLE READ.

## Ограничения
Полная сборка и интеграционные тесты в среде подготовки не выполнены: отсутствует nlohmann_json. Проверена компиляция слоя DbPool и синтаксис Python-теста. Seed содержит один товар и две операции, статус товара не согласован с историей; SQL не менялся. Статика поддерживается кодом при наличии dist, но неизменённый Dockerfile копирует только бинарник, а Kubernetes запускает фронтенд отдельно. Поэтому раздача статики именно бэкендом в текущем контейнере не подтверждена. Фронтенд не предоставлен, его прокси и совместимость дополнительных полей нужно проверить. Синхронное чтение сокетов не имеет таймаута; медленные клиенты могут занять рабочие потоки. Не заявляется полное прохождение приёмки.
