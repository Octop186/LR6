package main

import (
	"bufio"
	"database/sql"
	"fmt"
	"io"
	"strconv"
	"strings"
	"time"
	"unicode/utf8"
)

type Console struct {
	scanner *bufio.Scanner
	out     io.Writer
}

func (c *Console) read(prompt string) (string, error) {
	fmt.Fprint(c.out, prompt)
	if !c.scanner.Scan() {
		if err := c.scanner.Err(); err != nil {
			return "", err
		}
		return "", io.EOF
	}
	return strings.TrimSpace(c.scanner.Text()), nil
}

func (c *Console) number(prompt string) (int, error) {
	value, err := c.read(prompt)
	if err != nil {
		return 0, err
	}
	n, err := strconv.Atoi(value)
	if err != nil {
		return 0, fmt.Errorf("введите целое число")
	}
	return n, nil
}

func display(value any) string {
	switch v := value.(type) {
	case nil:
		return "—"
	case time.Time:
		return v.Format("2006-01-02")
	case []byte:
		return string(v)
	default:
		return fmt.Sprint(v)
	}
}

func (c *Console) printRows(rows *sql.Rows) error {
	defer rows.Close()
	headers, err := rows.Columns()
	if err != nil {
		return err
	}
	widths := make([]int, len(headers))
	for i, header := range headers {
		widths[i] = utf8.RuneCountInString(header)
	}
	var result [][]string
	for rows.Next() {
		values := make([]any, len(headers))
		pointers := make([]any, len(headers))
		for i := range values {
			pointers[i] = &values[i]
		}
		if err := rows.Scan(pointers...); err != nil {
			return err
		}
		line := make([]string, len(headers))
		for i, value := range values {
			line[i] = strings.NewReplacer("\n", " ", "\r", " ", "\t", " ").Replace(display(value))
			if width := utf8.RuneCountInString(line[i]); width > widths[i] {
				widths[i] = width
			}
		}
		result = append(result, line)
	}
	if err := rows.Err(); err != nil {
		return err
	}
	printLine := func(line []string) {
		for i, value := range line {
			if i > 0 {
				fmt.Fprint(c.out, " | ")
			}
			fmt.Fprintf(c.out, "%*s", -widths[i], value)
		}
		fmt.Fprintln(c.out)
	}
	printLine(headers)
	separators := make([]string, len(widths))
	for i, width := range widths {
		separators[i] = strings.Repeat("-", width)
	}
	fmt.Fprintln(c.out, strings.Join(separators, "-+-"))
	for _, line := range result {
		printLine(line)
	}
	fmt.Fprintf(c.out, "Получено строк: %d\n", len(result))
	return nil
}

func (c *Console) runSelect(db *sql.DB, query string, args ...any) error {
	rows, err := db.Query(query, args...)
	if err != nil {
		return err
	}
	return c.printRows(rows)
}
