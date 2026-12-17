BEGIN;

TRUNCATE test_products, test_operations RESTART IDENTITY CASCADE;

INSERT INTO test_products (name, status, created_at) VALUES
('Table',    'given',        now() - INTERVAL '40 days'),
('Chair',    'on warehouse', now() - INTERVAL '39 days'),
('Hammer',   'given',        now() - INTERVAL '38 days'),
('Drill',    'on warehouse', now() - INTERVAL '37 days'),
('Lamp',     'given',        now() - INTERVAL '36 days'),
('Shelf',    'reserved',     now() - INTERVAL '35 days'),
('Notebook', 'given',        now() - INTERVAL '34 days'),
('Monitor',  'given',        now() - INTERVAL '33 days'),
('Keyboard', 'on warehouse', now() - INTERVAL '32 days'),
('Mouse',    'reserved',     now() - INTERVAL '31 days'),
('Cable',    'given',        now() - INTERVAL '30 days'),
('Printer',  'given',        now() - INTERVAL '29 days'),
('Paper',    'on warehouse', now() - INTERVAL '28 days'),
('Stapler',  'on warehouse', now() - INTERVAL '27 days'),
('Marker',   'on warehouse', now() - INTERVAL '26 days');

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   7,    NULL,           'on warehouse',    now() - INTERVAL '10 days' FROM test_products WHERE name = 'Table'
UNION ALL
SELECT id, 'out',  5,    'on warehouse', 'on warehouse',    now() - INTERVAL '8 days'  FROM test_products WHERE name = 'Table'
UNION ALL
SELECT id, 'move', 2,    'on warehouse', 'given', now() - INTERVAL '5 days'  FROM test_products WHERE name = 'Table';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   3,    NULL,           'on warehouse',            now() - INTERVAL '10 days' FROM test_products WHERE name = 'Chair'
UNION ALL
SELECT id, 'in',   5,    NULL,           'on warehouse',            now() - INTERVAL '8 days'  FROM test_products WHERE name = 'Chair'
UNION ALL
SELECT id, 'move', 8,    'on warehouse', 'reserved',      now() - INTERVAL '5 days'  FROM test_products WHERE name = 'Chair'
UNION ALL
SELECT id, 'move', 8,    'reserved',     'on warehouse',  now() - INTERVAL '3 days'  FROM test_products WHERE name = 'Chair';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   7,    NULL,           'on warehouse',    now() - INTERVAL '10 days' FROM test_products WHERE name = 'Hammer'
UNION ALL
SELECT id, 'out',  7,    'on warehouse', 'given',    now() - INTERVAL '8 days'  FROM test_products WHERE name = 'Hammer';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   100000, NULL,         'on warehouse',    now() - INTERVAL '10 days' FROM test_products WHERE name = 'Drill'
UNION ALL
SELECT id, 'out',  10,    'on warehouse','on warehouse',    now() - INTERVAL '8 days'  FROM test_products WHERE name = 'Drill';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   7,    NULL,           'on warehouse',            now() - INTERVAL '10 days' FROM test_products WHERE name = 'Lamp'
UNION ALL
SELECT id, 'move', 7,    'on warehouse', 'reserved',      now() - INTERVAL '9 days'  FROM test_products WHERE name = 'Lamp'
UNION ALL
SELECT id, 'move', 7,    'reserved',     'on warehouse',  now() - INTERVAL '8 days'  FROM test_products WHERE name = 'Lamp'
UNION ALL
SELECT id, 'out',  6,    'on warehouse', 'on warehouse',            now() - INTERVAL '5 days'  FROM test_products WHERE name = 'Lamp'
UNION ALL
SELECT id, 'move', 1,    'on warehouse', 'given',         now() - INTERVAL '3 days'  FROM test_products WHERE name = 'Lamp';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   20,   NULL,           'on warehouse',            now() - INTERVAL '10 days' FROM test_products WHERE name = 'Shelf'
UNION ALL
SELECT id, 'in',   5,    NULL,           'on warehouse',            now() - INTERVAL '9 days'  FROM test_products WHERE name = 'Shelf'
UNION ALL
SELECT id, 'out',  8,    'on warehouse', 'on warehouse',            now() - INTERVAL '7 days'  FROM test_products WHERE name = 'Shelf'
UNION ALL
SELECT id, 'move', 17,   'on warehouse', 'reserved',      now() - INTERVAL '4 days'  FROM test_products WHERE name = 'Shelf';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   50,   NULL,           'on warehouse',    now() - INTERVAL '10 days' FROM test_products WHERE name = 'Notebook'
UNION ALL
SELECT id, 'out',  50,  'on warehouse',   'given',    now() - INTERVAL '6 days'  FROM test_products WHERE name = 'Notebook';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   4,    NULL,           'on warehouse',    now() - INTERVAL '10 days' FROM test_products WHERE name = 'Monitor'
UNION ALL
SELECT id, 'move', 4,    'on warehouse', 'given', now() - INTERVAL '7 days'  FROM test_products WHERE name = 'Monitor';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   15,   NULL,           'on warehouse',    now() - INTERVAL '10 days' FROM test_products WHERE name = 'Keyboard'
UNION ALL
SELECT id, 'out',  3,    'on warehouse', 'on warehouse',    now() - INTERVAL '8 days'  FROM test_products WHERE name = 'Keyboard'
UNION ALL
SELECT id, 'out',  2,    'on warehouse', 'on warehouse',    now() - INTERVAL '4 days'  FROM test_products WHERE name = 'Keyboard';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   12,   NULL,           'on warehouse',            now() - INTERVAL '10 days' FROM test_products WHERE name = 'Mouse'
UNION ALL
SELECT id, 'out',  12,   'on warehouse', 'given',            now() - INTERVAL '8 days'  FROM test_products WHERE name = 'Mouse'
UNION ALL
SELECT id, 'in',   6,    NULL,        'on warehouse',            now() - INTERVAL '5 days'  FROM test_products WHERE name = 'Mouse'
UNION ALL
SELECT id, 'move', 6,    'on warehouse', 'reserved',      now() - INTERVAL '2 days'  FROM test_products WHERE name = 'Mouse';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   100,  NULL,           'on warehouse',    now() - INTERVAL '10 days' FROM test_products WHERE name = 'Cable'
UNION ALL
SELECT id, 'out',  40,   'on warehouse', 'on warehouse',    now() - INTERVAL '8 days'  FROM test_products WHERE name = 'Cable'
UNION ALL
SELECT id, 'out',  40,   'on warehouse', 'on warehouse',    now() - INTERVAL '5 days'  FROM test_products WHERE name = 'Cable'
UNION ALL
SELECT id, 'out',  20,   'on warehouse', 'given',    now() - INTERVAL '2 days'  FROM test_products WHERE name = 'Cable';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   2,    NULL,           'on warehouse',            now() - INTERVAL '10 days' FROM test_products WHERE name = 'Printer'
UNION ALL
SELECT id, 'move', 2,    'on warehouse', 'reserved',      now() - INTERVAL '7 days'  FROM test_products WHERE name = 'Printer'
UNION ALL
SELECT id, 'move', 2,    'reserved',     'given',         now() - INTERVAL '3 days'  FROM test_products WHERE name = 'Printer';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   500,  NULL,           'on warehouse',    now() - INTERVAL '10 days' FROM test_products WHERE name = 'Paper'
UNION ALL
SELECT id, 'out',  120,  'on warehouse', 'on warehouse',    now() - INTERVAL '8 days'  FROM test_products WHERE name = 'Paper'
UNION ALL
SELECT id, 'in',   200,  NULL, 'on warehouse',    now() - INTERVAL '5 days'  FROM test_products WHERE name = 'Paper'
UNION ALL
SELECT id, 'out',  300,  'on warehouse', 'on warehouse',    now() - INTERVAL '1 day'   FROM test_products WHERE name = 'Paper';

INSERT INTO test_operations (product_id, type, quantity, from_status, to_status, created_at)
SELECT id, 'in',   1,    NULL,           'on warehouse',            now() - INTERVAL '10 days' FROM test_products WHERE name = 'Stapler'
UNION ALL
SELECT id, 'move', 1,    'on warehouse', 'given',         now() - INTERVAL '6 days'  FROM test_products WHERE name = 'Stapler'
UNION ALL
SELECT id, 'move', 1,    'given',        'on warehouse',  now() - INTERVAL '2 days'  FROM test_products WHERE name = 'Stapler';

COMMIT;