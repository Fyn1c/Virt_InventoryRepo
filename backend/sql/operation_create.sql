INSERT INTO
    test_operations(product_id, type, quantity, from_status, to_status)
VALUES
    (
        $1,
        $2,
        NULLIF($3, '') :: integer,
        NULLIF($4, ''),
        NULLIF($5, '')
    ) RETURNING id,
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

