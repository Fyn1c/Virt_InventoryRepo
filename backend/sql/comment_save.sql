UPDATE
    test_operations
SET
    comment = $2
WHERE
    id = $1 RETURNING comment