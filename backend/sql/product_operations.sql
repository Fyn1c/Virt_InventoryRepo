SELECT
    id,
    product_id,
    (
        SELECT
            name
        FROM
            test_products
        WHERE
            id = $ 1
    ),
    type,
    quantity,
    to_status,
    to_char(
        created_at AT TIME ZONE 'UTC',
        'YYYY-MM-DD"T"HH24:MI:SS.US"Z"'
    ),
    from_status
FROM
    test_operations
WHERE
    product_id = $ 1
ORDER BY
    created_at DESC,
    id DESC