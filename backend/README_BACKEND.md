# Backend: numeric statuses and response validation

This archive is a reconstruction of the changes described in the 8 December audit, based on the latest uploaded sources and the SQL files in the 7 December backend_final.zip. It is not a byte-for-byte copy of the inaccessible research archive. Merge the `backend/` directory into your existing `backend/` (do not delete the existing Dockerfile, SQL or other project files). SQL from the older archive is included unchanged; if the repository has different current SQL files, keep the current files. No changes to frontend, database schema, deployment, Dockerfile, shell scripts or business rules.

## Status contract

| JSON | DB | UI label |
|---|---|---|
| 1 | on warehouse | На складе |
| 2 | given | Выдано |
| 3 | reserved | В резерве |

`db_mapping.h`: enum class ProductStatus; strict conversion from DB strings to enum and then integer. Unknown DB values throw; no default status or fallback to Russian strings. Incoming move requests accept integers 1–3 and legacy Russian labels (upper/lower initial letter). Numeric strings, floats, booleans and unknown values are rejected. DB continues storing original English strings. Existing request types (English and legacy Russian) remain supported. Output operation types are `income`, `write_down`, `moving` for compatibility with the current Jornal.tsx.

Product (GET list / GET detail / POST create):
```json
{"id":12,"name":"Chair","status":1,"statusId":1,"createdAt":"2026-12-08T10:00:00Z","stock":7,"remains":7,"actions":""}
```
GET detail also returns `operations` (array). GET /api/statuses returns `{"statuses":[1,2,3]}`.

POST /api/products/12/operations accepts `{"type":"moving","quantity":2,"targetStatus":3}`. Example response:
```json
{"id":42,"productId":12,"productName":"Chair","name":"Chair","type":"moving","quantity":2,"createdAt":"2026-12-08T10:15:30.123456Z","date":"2026-12-08T10:15:30.123456Z","resultStatus":3,"previousStatus":1,"fromStatus":1,"toStatus":3,"targetStatus":3,"status":3,"statusId":3}
```
For income and write_down, all seven status fields are null. Historical moving records may have quantity=null (the original seed permits this). New requests preserve existing quantity validation and move default. The former textual `from → to` display must be assembled in React, not transmitted by the API. Product names and human-readable errors may still contain Russian text; status values do not.

## Response validation

`validation.h/.cpp`: ResponseContract and validateResponse/checkedDump. Checks required fields and types, numeric ranges (including JS safe integer bounds for long IDs and stock), UTC timestamps emitted by existing SQL, aliases, nested operations and error objects. Nonnegative stock; status aliases must agree. Malformed results throw before serialization and become HTTP 500 in server.cpp. For POST product and POST operation, validation and serialization occur inside the existing transaction mechanism, before COMMIT. Malformed results roll back. For errors, server.cpp validates JSON before writing the HTTP response and uses a fixed structured 500 fallback if validation fails. HTTP 204 remains empty; static HTML/CSS/JS are not API JSON. No SQL or movement/stock business rules altered. Unknown extra fields in response objects are not rejected; required fields are checked.

## Frontend handoff (no frontend file modified)

Define a common type and display map:
```ts
export type StatusId = 1 | 2 | 3;
export const STATUS_LABELS: Record<StatusId, string> = {
  1: "На складе", 2: "Выдано", 3: "В резерве"
};
```
- `TableGootsRegister.tsx`: Goods.status and statusId are StatusId. Render `STATUS_LABELS[item.status]`, not item.status.
- `Api.ts`: StatusesResponse.statuses becomes StatusId[]; createOperation targetStatus?: StatusId and createMoving targetStatus: StatusId.
- `Moving.tsx`: Status becomes StatusId, state StatusId | ""; set select option values to 1/2/3 and convert nonempty e.target.value with Number, checking it is 1/2/3. App callback type follows Moving.
- `Jornal.tsx`: targetStatus, resultStatus, status, statusId, fromStatus, toStatus, previousStatus are StatusId | null; quantity is number | null; render `item.targetStatus == null ? "—" : STATUS_LABELS[item.targetStatus]`. For transitions use fromStatus and toStatus. Use productName as a fallback instead of `Товар #id` when the product is hidden by search. Operation type is income/write_down/moving; current switch already handles them.
- Current React will display digits until adapted; legacy Russian move input still works.

## Verification

CMake configuration attempted in the current environment but stopped because `nlohmann_json` development package was not installed. Full C++ compilation, CTest and live HTTP/DB integration tests are not verified here. Run in your normal project environment:
```sh
docker build --no-cache -t backend-container:latest ./backend
```
Or with the local dependencies installed:
```sh
cmake -S backend -B build/backend
cmake --build build/backend
ctest --test-dir build/backend --output-on-failure
```
The C++ test was extended to cover numeric statuses, legacy input, invalid response fields and nested operations. The old Python test is unchanged as it was outside the requested C++ change scope. Its old assertions on Russian operation types and statuses (lines 32, 41–43) must be updated before using it against the numeric API: income type `income`; moving status/statusId/toStatus/targetStatus 3, fromStatus 1; product status 3. Do not treat the old Python integration test as a passing verification of the new API.

Changed files: include/db_mapping.h, include/operation_json.h, include/validation.h, src/validation.cpp, src/product_routes.cpp, src/operations_routes.cpp, src/server.cpp, tests/validation_test.cpp, README_BACKEND.md. Existing CMake, SQL, api_test.py and other source files retained from the latest uploaded versions (SQL from prior archive).
