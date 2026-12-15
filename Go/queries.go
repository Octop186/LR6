package main

import (
	"database/sql"
	"fmt"
	"os"
	"path/filepath"
	"strings"
)

type Query struct {
	Title string
	SQL   string
}

func loadQueries(directory string) ([]Query, error) {
	titlesData, err := os.ReadFile(filepath.Join(directory, "query_titles.txt"))
	if err != nil {
		return nil, err
	}
	sqlData, err := os.ReadFile(filepath.Join(directory, "queries.sql"))
	if err != nil {
		return nil, err
	}
	var titles, statements []string
	for _, line := range strings.Split(string(titlesData), "\n") {
		if line = strings.TrimSpace(line); line != "" {
			titles = append(titles, line)
		}
	}
	for _, statement := range strings.Split(string(sqlData), ";") {
		if statement = strings.TrimSpace(statement); statement != "" {
			statements = append(statements, statement+";")
		}
	}
	if len(titles) != 10 || len(statements) != len(titles) {
		return nil, fmt.Errorf("ожидается 10 SQL-запросов и 10 названий")
	}
	queries := make([]Query, len(titles))
	for i := range titles {
		queries[i] = Query{Title: titles[i], SQL: statements[i]}
	}
	return queries, nil
}

func (c *Console) queryMenu(db *sql.DB, queries []Query) error {
	for {
		fmt.Fprintln(c.out, "\nSQL-запросы:")
		for _, query := range queries {
			fmt.Fprintln(c.out, query.Title)
		}
		fmt.Fprintln(c.out, "0. Назад")
		choice, err := c.number("Номер запроса: ")
		if err != nil {
			return err
		}
		if choice == 0 {
			return nil
		}
		if choice < 1 || choice > len(queries) {
			fmt.Fprintln(c.out, "Нет такого запроса.")
			continue
		}
		query := queries[choice-1]
		fmt.Fprintln(c.out, "\n"+query.Title+"\n"+query.SQL+"\n")
		if err := c.runSelect(db, query.SQL); err != nil {
			fmt.Fprintln(c.out, "Ошибка SQL:", err)
		}
	}
}
