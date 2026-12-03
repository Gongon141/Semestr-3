package tasks

import (
	"fmt"
	"io"

	"lab2/structures"
)

func RunTree(input io.Reader, output io.Writer) error {
	var tree structures.FullBinaryTree
	for {
		value, err := readInteger(input)
		if err != nil {
			return fmt.Errorf("ожидалось число или завершающий ноль")
		}
		if value == 0 {
			break
		}
		tree.InsertSearchValue(value)
	}
	return tree.PrintForks(output)
}
