SELECT
    o.id,
    o.product_id,
    p.name,
    o.type,
    o.quantity,
    o.to_status,
    to_char(
        o.created_at AT TIME ZONE 'UTC',
        'YYYY-MM-DD"T"HH24:MI:SS.US"Z"'
    ),
    o.from_status
FROM
    test_operations o
    JOIN test_products p ON p.id = o.product_id
ORDER BY
    o.created_at DESC,
    o.id DESC