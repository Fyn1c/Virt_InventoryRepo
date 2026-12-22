SELECT id, status
FROM test_products
WHERE btrim(name) COLLATE "C" = $1::text COLLATE "C"
ORDER BY id
LIMIT 2
