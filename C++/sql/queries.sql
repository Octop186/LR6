SELECT e.name AS equipment, m.name AS manufacturer, c.name AS category,
       e.daily_rate, e.quantity
FROM equipment e
INNER JOIN manufacturers m ON m.id = e.manufacturer_id
INNER JOIN categories c ON c.id = e.category_id
ORDER BY c.name, e.name;

SELECT name, daily_rate, quantity
FROM equipment
ORDER BY daily_rate DESC, id
LIMIT 5;

SELECT name, daily_rate
FROM equipment
WHERE daily_rate < (SELECT AVG(daily_rate) FROM equipment)
ORDER BY daily_rate, name;

SELECT m.name AS manufacturer, COUNT(e.id) AS positions,
       COALESCE(SUM(e.quantity), 0) AS total_quantity
FROM manufacturers m
LEFT JOIN equipment e ON e.manufacturer_id = m.id
GROUP BY m.id, m.name
ORDER BY total_quantity DESC, m.name;

SELECT c.name, c.phone
FROM customers c
WHERE NOT EXISTS (SELECT 1 FROM rentals r WHERE r.customer_id = c.id)
ORDER BY c.name;

SELECT r.id, c.name AS customer, e.name AS equipment,
       r.issue_date, r.due_date
FROM rentals r
JOIN customers c ON c.id = r.customer_id
JOIN equipment e ON e.id = r.equipment_id
WHERE r.return_date IS NULL
ORDER BY r.due_date, r.id;

SELECT c.name AS category, COUNT(e.id) AS positions,
       ROUND(AVG(e.daily_rate), 2) AS average_rate
FROM equipment e
RIGHT JOIN categories c ON c.id = e.category_id
GROUP BY c.id, c.name
ORDER BY c.name;

SELECT c.name AS category, COUNT(e.id) AS positions
FROM categories c
JOIN equipment e ON e.category_id = c.id
GROUP BY c.id, c.name
HAVING COUNT(e.id) > 1
ORDER BY positions DESC, c.name;

SELECT e.name AS equipment, COUNT(r.id) AS rental_count
FROM equipment e
LEFT JOIN rentals r ON r.equipment_id = e.id
GROUP BY e.id, e.name
ORDER BY rental_count DESC, e.name;

SELECT c.name AS customer, e.name AS equipment, r.due_date,
       CURRENT_DATE - r.due_date AS overdue_days
FROM rentals r
JOIN customers c ON c.id = r.customer_id
JOIN equipment e ON e.id = r.equipment_id
WHERE r.return_date IS NULL AND r.due_date < CURRENT_DATE
ORDER BY overdue_days DESC, r.id;
