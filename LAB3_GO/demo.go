package main

import (
	"bytes"
	"fmt"
	"io"
	"os"
	"path/filepath"

	"lab3/structures"
)

// Любая структура с этими двумя методами подходит для демонстрации.
type stored interface {
	Save(io.Writer, structures.Format) error
	Load(io.Reader, structures.Format) error
}

type example struct {
	name     string
	source   stored
	restored stored
}

func examples() []example {
	var array structures.Array
	array.PushBack("первый элемент")
	array.PushBack("второй элемент")
	var single structures.SinglyList
	single.PushBack("A")
	single.PushBack("B")
	var double structures.DoublyList
	double.PushBack("A")
	double.PushBack("B")
	var queue structures.Queue
	queue.Push("первый")
	queue.Push("второй")
	var stack structures.Stack
	stack.Push("низ")
	stack.Push("верх")
	var tree structures.FullBinaryTree
	tree.Insert("корень")
	tree.AddChildren("корень", "левый", "правый")
	chains := structures.NewChainedHash(8)
	cuckoo := structures.NewCuckooHash(8)
	chains.Set("один", 1)
	chains.Set("два", 2)
	cuckoo.Set("один", 1)
	cuckoo.Set("два", 2)
	return []example{
		{"array", &array, &structures.Array{}},
		{"singly_list", &single, &structures.SinglyList{}},
		{"doubly_list", &double, &structures.DoublyList{}},
		{"queue", &queue, &structures.Queue{}},
		{"stack", &stack, &structures.Stack{}},
		{"tree", &tree, &structures.FullBinaryTree{}},
		{"chained_hash", chains, &structures.ChainedHash{}},
		{"cuckoo_hash", cuckoo, &structures.CuckooHash{}},
	}
}

func roundTrip(item example, dir string, format structures.Format) error {
	var buffer bytes.Buffer
	if err := item.source.Save(&buffer, format); err != nil {
		return err
	}
	if dir == "" {
		return item.restored.Load(&buffer, format)
	}
	path := filepath.Join(dir, item.name+"."+string(format))
	if err := os.WriteFile(path, buffer.Bytes(), 0644); err != nil {
		return err
	}
	file, err := os.Open(path)
	if err != nil {
		return err
	}
	defer file.Close()
	return item.restored.Load(file, format)
}

func runDemo(dir string, output io.Writer) error {
	if dir != "" {
		if err := os.MkdirAll(dir, 0755); err != nil {
			return err
		}
	}
	for _, item := range examples() {
		for _, format := range []structures.Format{structures.Text, structures.Binary} {
			if err := roundTrip(item, dir, format); err != nil {
				return fmt.Errorf("%s: %w", item.name, err)
			}
			fmt.Fprintf(output, "%s.%s — данные восстановлены\n", item.name, format)
		}
	}
	return nil
}
