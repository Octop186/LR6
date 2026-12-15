package main

import (
	"bufio"
	"errors"
	"fmt"
	"io"
	"os"
)

func run() error {
	queries, err := loadQueries("sql")
	if err != nil {
		return fmt.Errorf("загрузка SQL: %w", err)
	}
	db, err := connectDB()
	if err != nil {
		return fmt.Errorf("подключение к PostgreSQL: %w", err)
	}
	defer db.Close()
	c := Console{scanner: bufio.NewScanner(os.Stdin), out: os.Stdout}
	fmt.Fprintln(c.out, "Подключено к PostgreSQL.")
	for {
		fmt.Fprintln(c.out, "\nПрокат спортивного инвентаря")
		for i, table := range tables {
			fmt.Fprintf(c.out, "%d. %s\n", i+1, table.Title)
		}
		fmt.Fprintln(c.out, "6. SQL-запросы\n0. Выход")
		choice, err := c.number("Выбор: ")
		if err != nil {
			if errors.Is(err, io.EOF) {
				return nil
			}
			fmt.Fprintln(c.out, "Ошибка:", err)
			continue
		}
		switch {
		case choice == 0:
			return nil
		case choice >= 1 && choice <= len(tables):
			err = c.tableMenu(db, tables[choice-1])
		case choice == 6:
			err = c.queryMenu(db, queries)
		default:
			fmt.Fprintln(c.out, "Нет такого пункта.")
		}
		if errors.Is(err, io.EOF) {
			return nil
		}
		if err != nil {
			fmt.Fprintln(c.out, "Ошибка:", err)
		}
	}
}

func main() {
	if err := run(); err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
}
