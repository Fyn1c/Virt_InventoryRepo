INSERT INTO
    test_products (name, status)
VALUES
    ($ 1, $ 2) RETURNING id,
    name,
    status,
    to_char(
        created_at AT TIME ZONE 'UTC',
        'YYYY-MM-DD"T"HH24:MI:SS"Z"'
    )