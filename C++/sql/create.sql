BEGIN;

CREATE TABLE manufacturers (
    id SERIAL PRIMARY KEY,
    name VARCHAR(150) NOT NULL UNIQUE CHECK (btrim(name) <> '')
);

CREATE TABLE categories (
    id SERIAL PRIMARY KEY,
    name VARCHAR(80) NOT NULL UNIQUE CHECK (btrim(name) <> '')
);

CREATE TABLE equipment (
    id SERIAL PRIMARY KEY,
    name VARCHAR(200) NOT NULL CHECK (btrim(name) <> ''),
    manufacturer_id INT NOT NULL REFERENCES manufacturers(id),
    category_id INT NOT NULL REFERENCES categories(id),
    daily_rate INT NOT NULL CHECK (daily_rate > 0),
    quantity INT NOT NULL DEFAULT 1 CHECK (quantity >= 0)
);

CREATE TABLE customers (
    id SERIAL PRIMARY KEY,
    name VARCHAR(150) NOT NULL CHECK (btrim(name) <> ''),
    phone VARCHAR(30)
);

CREATE TABLE rentals (
    id SERIAL PRIMARY KEY,
    equipment_id INT NOT NULL REFERENCES equipment(id),
    customer_id INT NOT NULL REFERENCES customers(id),
    issue_date DATE NOT NULL DEFAULT CURRENT_DATE,
    due_date DATE NOT NULL CHECK (due_date >= issue_date),
    return_date DATE CHECK (return_date >= issue_date)
);

INSERT INTO manufacturers(name) VALUES
('Nordway'), ('Forward'), ('Stels'), ('Torres'),
('Demix'), ('Fischer'), ('Head'), ('Mad Wave');

INSERT INTO categories(name) VALUES
('Велосипеды'), ('Зимний спорт'), ('Игровой спорт'),
('Туризм'), ('Водный спорт'), ('Фитнес');

INSERT INTO equipment(name, manufacturer_id, category_id, daily_rate, quantity) VALUES
('Горный велосипед Forward', 2, 1, 700, 4),
('Городской велосипед Stels', 3, 1, 450, 5),
('Беговые лыжи Fischer', 6, 2, 500, 6),
('Коньки Nordway', 1, 2, 300, 8),
('Футбольный мяч Torres', 4, 3, 150, 7),
('Волейбольный мяч Torres', 4, 3, 180, 5),
('Теннисная ракетка Head', 7, 3, 350, 4),
('Туристические палки Nordway', 1, 4, 220, 3),
('Коврик для фитнеса Demix', 5, 6, 100, 8),
('Гантели Demix', 5, 6, 200, 4);

INSERT INTO customers(name, phone) VALUES
('Алексей Орлов', '100-101'), ('Мария Волкова', '100-102'),
('Илья Соколов', '100-103'), ('Анна Лебедева', '100-104'),
('Денис Козлов', '100-105'), ('Ольга Морозова', '100-106'),
('Никита Павлов', '100-107');

INSERT INTO rentals(equipment_id, customer_id, issue_date, due_date, return_date) VALUES
(1, 1, CURRENT_DATE - 20, CURRENT_DATE - 17, CURRENT_DATE - 18),
(3, 2, CURRENT_DATE - 10, CURRENT_DATE - 7, CURRENT_DATE - 6),
(4, 3, CURRENT_DATE - 5, CURRENT_DATE - 2, NULL),
(1, 4, CURRENT_DATE - 2, CURRENT_DATE + 2, NULL),
(5, 2, CURRENT_DATE - 1, CURRENT_DATE + 2, NULL),
(7, 5, CURRENT_DATE - 9, CURRENT_DATE - 6, CURRENT_DATE - 6),
(1, 3, CURRENT_DATE - 30, CURRENT_DATE - 27, CURRENT_DATE - 27);

COMMIT;
