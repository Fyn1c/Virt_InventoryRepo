<<<<<<< HEAD
SELECT o.id, o.product_id, p.name, o.type, o.quantity, o.to_status,
       to_char(o.created_at AT TIME ZONE 'UTC','YYYY-MM-DD"T"HH24:MI:SS.US"Z"'),
       o.from_status, to_jsonb(o)->>'comment'
FROM test_operations o JOIN test_products p ON p.id=o.product_id
WHERE o.product_id=$1 ORDER BY o.created_at DESC, o.id DESC
=======
SELECT
    id,
    product_id,
    (
        SELECT
            name
        FROM
            test_products
        WHERE
            id = $1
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
    product_id = $1
ORDER BY
    created_at DESC,
    id DESC
>>>>>>> 8230fbb14e35704f8b3113d8495531921ddaa3c8
