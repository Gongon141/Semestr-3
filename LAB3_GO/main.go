package main

import (
	"bufio"
	"errors"
	"fmt"
	"io"
	"os"
	"strconv"
	"strings"

	"lab3/console"
)

var menu = []struct {
	name  string
	title string
}{
	{"array", "Массив"},
	{"slist", "Односвязный список"},
	{"dlist", "Двусвязный список"},
	{"queue", "Очередь"},
	{"stack", "Стек"},
	{"tree", "Дерево"},
	{"chains", "Хеш-таблица с цепочками"},
	{"cuckoo", "Хеш-таблица с кукушкой"},
}

func runMenu(input *bufio.Reader, output io.Writer) error {
	fmt.Fprintln(output, "Выбери структуру")
	for i, item := range menu {
		fmt.Fprintf(output, "%d. %s\n", i+1, item.title)
	}
	fmt.Fprintln(output, "0. Выход")

	for {
		fmt.Fprint(output, "Номер: ")
		line, readErr := input.ReadString('\n')
		if readErr != nil && readErr != io.EOF {
			return readErr
		}
		number, err := strconv.Atoi(strings.TrimSpace(line))
		if err == nil && number >= 0 && number <= len(menu) {
			if number == 0 {
				return nil
			}
			fmt.Fprintln(output, "Введи help для списка команд или exit для выхода.")
			return console.Run(menu[number-1].name, input, output)
		}
		if readErr == io.EOF {
			return nil
		}
		fmt.Fprintf(output, "Введи число от 0 до %d.\n", len(menu))
	}
}

func printUsage(output io.Writer) {
	fmt.Fprintln(output, "Меню: ./lab3")
	fmt.Fprintln(output, "Команды: ./lab3 --interactive структура")
	fmt.Fprintln(output, "Структуры: array, slist, dlist, queue, stack, tree, chains, cuckoo")
	fmt.Fprintln(output, "Демонстрация сохранения: ./lab3 --demo или ./lab3 каталог")
}

func run(args []string, input io.Reader, output io.Writer) error {
	if len(args) == 0 {
		return runMenu(bufio.NewReader(input), output)
	}
	if len(args) == 2 && args[0] == "--interactive" {
		return console.Run(args[1], bufio.NewReader(input), output)
	}
	if len(args) != 1 || args[0] == "--interactive" {
		return errors.New("проверь параметры командой ./lab3 --help")
	}

	switch args[0] {
	case "--help":
		printUsage(output)
		return nil
	case "--demo":
		return runDemo("", output)
	default:
		return runDemo(args[0], output)
	}
}

func main() {
	if err := run(os.Args[1:], os.Stdin, os.Stdout); err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
}
