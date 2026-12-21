SELECT
    COALESCE(
        SUM(
            CASE
                WHEN o.type = 'in' THEN o.quantity
                WHEN o.type = 'out' THEN - o.quantity
                ELSE 0
            END
        ),
        0
    )
FROM
    test_operations o
WHERE
    o.product_id = $ 1