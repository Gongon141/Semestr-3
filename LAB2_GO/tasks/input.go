package tasks

import (
	"fmt"
	"io"
	"strconv"
)

// Читаем десятичное целое. Начальный ноль сам по себе не меняет основание.
func readInteger(input io.Reader) (int64, error) {
	var token string
	if _, err := fmt.Fscan(input, &token); err != nil {
		return 0, err
	}
	return strconv.ParseInt(token, 10, 64)
}
