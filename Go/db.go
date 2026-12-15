package main

import (
	"context"
	"database/sql"
	"net"
	"net/url"
	"os"
	"time"

	_ "github.com/lib/pq"
)

func envOr(key, fallback string) string {
	if value := os.Getenv(key); value != "" {
		return value
	}
	return fallback
}

func connectDB() (*sql.DB, error) {
	address := url.URL{
		Scheme: "postgres",
		Host:   net.JoinHostPort(envOr("PGHOST", "localhost"), envOr("PGPORT", "5432")),
		Path:   "/" + envOr("PGDATABASE", "sport_rental"),
		User:   url.User(envOr("PGUSER", "postgres")),
	}
	if password, ok := os.LookupEnv("PGPASSWORD"); ok {
		address.User = url.UserPassword(envOr("PGUSER", "postgres"), password)
	}
	options := address.Query()
	options.Set("sslmode", envOr("PGSSLMODE", "disable"))
	address.RawQuery = options.Encode()
	db, err := sql.Open("postgres", address.String())
	if err != nil {
		return nil, err
	}
	ctx, cancel := context.WithTimeout(context.Background(), 5*time.Second)
	defer cancel()
	if err = db.PingContext(ctx); err != nil {
		db.Close()
		return nil, err
	}
	return db, nil
}
