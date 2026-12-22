SELECT
    EXISTS (
        SELECT
            1
        FROM
            pg_attribute
        WHERE
            attrelid = 'test_operations' :: regclass
            AND attname = 'comment'
            AND NOT attisdropped
    )