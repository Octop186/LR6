package main

import (
	"database/sql"
	"fmt"
	"io"
	"strings"
)

type Field struct {
	Name      string
	Label     string
	Nullable  bool
	Default   string
	Reference string
}

type Table struct {
	Name   string
	Title  string
	Fields []Field
}

var tables = []Table{
	{"manufacturers", "Производители", []Field{
		{Name: "name", Label: "Производитель"},
	}},
	{"categories", "Категории", []Field{
		{Name: "name", Label: "Категория"},
	}},
	{"equipment", "Инвентарь", []Field{
		{Name: "name", Label: "Название"},
		{Name: "manufacturer_id", Label: "ID производителя", Reference: "manufacturers"},
		{Name: "category_id", Label: "ID категории", Reference: "categories"},
		{Name: "daily_rate", Label: "Цена за день, руб."},
		{Name: "quantity", Label: "Количество", Default: "1"},
	}},
	{"customers", "Клиенты", []Field{
		{Name: "name", Label: "Имя клиента"},
		{Name: "phone", Label: "Телефон", Nullable: true},
	}},
	{"rentals", "Аренда", []Field{
		{Name: "equipment_id", Label: "ID инвентаря", Reference: "equipment"},
		{Name: "customer_id", Label: "ID клиента", Reference: "customers"},
		{Name: "issue_date", Label: "Дата выдачи (ГГГГ-ММ-ДД)", Default: "today"},
		{Name: "due_date", Label: "Вернуть до (ГГГГ-ММ-ДД)"},
		{Name: "return_date", Label: "Дата возврата (ГГГГ-ММ-ДД)", Nullable: true},
	}},
}

func (t Table) columns() []string {
	names := make([]string, len(t.Fields))
	for i, field := range t.Fields {
		names[i] = field.Name
	}
	return names
}

func (c *Console) showTable(db *sql.DB, table Table) error {
	fmt.Fprintln(c.out, "\n"+table.Title)
	return c.runSelect(db, "SELECT id, "+strings.Join(table.columns(), ", ")+" FROM "+table.Name+" ORDER BY id")
}

func (c *Console) readFields(db *sql.DB, table Table, current []any) ([]any, error) {
	values := make([]any, len(table.Fields))
	for i, field := range table.Fields {
		if field.Reference != "" {
			fmt.Fprintln(c.out, "Доступные записи:")
			if err := c.runSelect(db, "SELECT id, name FROM "+field.Reference+" ORDER BY id"); err != nil {
				return nil, err
			}
		}
		prompt := field.Label
		if current != nil {
			prompt += " [" + display(current[i]) + ", Enter — оставить]"
		} else if field.Default != "" {
			prompt += " [Enter — " + field.Default + "]"
		}
		if field.Nullable {
			prompt += " [NULL — пустое значение]"
		}
		value, err := c.read(prompt + ": ")
		if err != nil {
			return nil, err
		}
		switch {
		case value == "" && current != nil:
			values[i] = current[i]
		case strings.EqualFold(value, "NULL") && field.Nullable:
			values[i] = nil
		case value == "" && field.Nullable:
			values[i] = nil
		case value == "" && field.Default != "":
			values[i] = field.Default
		case value == "":
			return nil, fmt.Errorf("поле %s обязательно", field.Label)
		default:
			values[i] = value
		}
	}
	return values, nil
}

func insertSQL(table Table) string {
	placeholders := make([]string, len(table.Fields))
	for i := range placeholders {
		placeholders[i] = fmt.Sprintf("$%d", i+1)
	}
	return "INSERT INTO " + table.Name + " (" + strings.Join(table.columns(), ", ") + ") VALUES (" + strings.Join(placeholders, ", ") + ") RETURNING id"
}

func updateSQL(table Table) string {
	assignments := make([]string, len(table.Fields))
	for i, field := range table.Fields {
		assignments[i] = fmt.Sprintf("%s = $%d", field.Name, i+1)
	}
	return "UPDATE " + table.Name + " SET " + strings.Join(assignments, ", ") + fmt.Sprintf(" WHERE id = $%d", len(assignments)+1)
}

func (c *Console) addRecord(db *sql.DB, table Table) error {
	values, err := c.readFields(db, table, nil)
	if err != nil {
		return err
	}
	var id int
	if err := db.QueryRow(insertSQL(table), values...).Scan(&id); err != nil {
		return err
	}
	fmt.Fprintf(c.out, "Запись добавлена. ID: %d\n", id)
	return nil
}

func (c *Console) readID() (int, error) {
	id, err := c.number("ID записи: ")
	if err != nil {
		return 0, err
	}
	if id <= 0 {
		return 0, fmt.Errorf("ID должен быть положительным")
	}
	return id, nil
}

func (c *Console) editRecord(db *sql.DB, table Table) error {
	if err := c.showTable(db, table); err != nil {
		return err
	}
	id, err := c.readID()
	if err != nil {
		return err
	}
	current := make([]any, len(table.Fields))
	pointers := make([]any, len(current))
	for i := range current {
		pointers[i] = &current[i]
	}
	query := "SELECT " + strings.Join(table.columns(), ", ") + " FROM " + table.Name + " WHERE id = $1"
	if err := db.QueryRow(query, id).Scan(pointers...); err != nil {
		return err
	}
	values, err := c.readFields(db, table, current)
	if err != nil {
		return err
	}
	result, err := db.Exec(updateSQL(table), append(values, id)...)
	return c.reportChange(result, err, "Запись изменена.")
}

func (c *Console) reportChange(result sql.Result, err error, message string) error {
	if err != nil {
		return err
	}
	count, err := result.RowsAffected()
	if err != nil {
		return err
	}
	if count == 0 {
		return fmt.Errorf("запись не найдена")
	}
	fmt.Fprintln(c.out, message)
	return nil
}

func (c *Console) deleteRecord(db *sql.DB, table Table) error {
	if err := c.showTable(db, table); err != nil {
		return err
	}
	id, err := c.readID()
	if err != nil {
		return err
	}
	answer, err := c.read("Удалить запись? (да/нет): ")
	if err != nil {
		return err
	}
	if !strings.EqualFold(answer, "да") {
		fmt.Fprintln(c.out, "Удаление отменено.")
		return nil
	}
	result, err := db.Exec("DELETE FROM "+table.Name+" WHERE id = $1", id)
	return c.reportChange(result, err, "Запись удалена.")
}

func (c *Console) tableMenu(db *sql.DB, table Table) error {
	for {
		fmt.Fprintf(c.out, "\n%s\n1. Показать таблицу\n2. Добавить запись\n3. Изменить запись\n4. Удалить запись\n0. Назад\n", table.Title)
		choice, err := c.number("Выбор: ")
		if err != nil {
			return err
		}
		switch choice {
		case 0:
			return nil
		case 1:
			err = c.showTable(db, table)
		case 2:
			err = c.addRecord(db, table)
		case 3:
			err = c.editRecord(db, table)
		case 4:
			err = c.deleteRecord(db, table)
		default:
			fmt.Fprintln(c.out, "Нет такого пункта.")
		}
		if err != nil {
			if err == io.EOF {
				return err
			}
			fmt.Fprintln(c.out, "Ошибка:", err)
		}
	}
}
