SELECT
    p.id,
    p.name,
    p.status,
    to_char(
        p.created_at AT TIME ZONE 'UTC',
        'YYYY-MM-DD"T"HH24:MI:SS"Z"'
    ),
    COALESCE(
        SUM(
            CASE
                WHEN o.type = 'in' THEN o.quantity
                WHEN o.type = 'out' THEN - o.quantity
                ELSE 0
            END
        ),
        0
    ) AS stock
FROM
    test_products p
    LEFT JOIN test_operations o ON o.product_id = p.id
WHERE
    (
        $ 1 = ''
        OR strpos(lower(p.name), lower($ 1)) > 0
    )
GROUP BY
    p.id
ORDER BY
    CASE
        WHEN $ 2 = 'name' THEN p.name
    END,
    CASE
        WHEN $ 2 = 'stock' THEN COALESCE(
            SUM(
                CASE
                    WHEN o.type = 'in' THEN o.quantity
                    WHEN o.type = 'out' THEN - o.quantity
                    ELSE 0
                END
            ),
            0
        )
    END,
    p.id