package console

import (
	"bufio"
	"errors"
	"fmt"
	"io"
	"os"
	"strconv"
	"strings"
	"unicode"

	"lab3/structures"
)

type stored interface {
	Save(io.Writer, structures.Format) error
	Load(io.Reader, structures.Format) error
}

type handler func([]string, io.Writer) bool

const (
	arrayHelp  = "push <значение> | insert <индекс> <значение> | set <индекс> <значение>\nget <индекс> | remove <индекс> | print | size"
	listHelp   = "pushfront <значение> | pushback <значение> | before <ключ> <значение> | after <ключ> <значение>\npopfront | popback | remove <значение> | removebefore <ключ> | removeafter <ключ>\nget <индекс> | contains <значение> | print | reverse"
	linearHelp = "push <значение> | pop | peek | print"
	treeHelp   = "insert <значение> | children <родитель> <левый> <правый>\nremove <значение> | contains <значение> | full | print"
	hashHelp   = "set <ключ> <число> | get <ключ> | remove <ключ> | size"
	fileHelp   = "save text|binary <файл> | load text|binary <файл> | exit"
)

// Run открывает пустую структуру и читает её команды до exit или конца ввода.
func Run(name string, input *bufio.Reader, output io.Writer) error {
	switch name {
	case "array":
		array := &structures.Array{}
		return readCommands(array, arrayHelp, func(args []string, out io.Writer) bool {
			return arrayCommand(array, args, out)
		}, input, output)
	case "slist":
		return runList(&structures.SinglyList{}, input, output)
	case "dlist":
		return runList(&structures.DoublyList{}, input, output)
	case "queue":
		return runLinear(&structures.Queue{}, "Начало -> ", "<- конец", input, output)
	case "stack":
		return runLinear(&structures.Stack{}, "Вершина -> ", "", input, output)
	case "tree":
		tree := &structures.FullBinaryTree{}
		return readCommands(tree, treeHelp, func(args []string, out io.Writer) bool {
			return treeCommand(tree, args, out)
		}, input, output)
	case "chains":
		return runHash(structures.NewChainedHash(8), input, output)
	case "cuckoo":
		return runHash(structures.NewCuckooHash(8), input, output)
	default:
		return fmt.Errorf("неизвестная структура %q", name)
	}
}

// Разбираем одну строку. Кавычки позволяют передать значение или путь с пробелами.
func splitCommand(line string) ([]string, error) {
	var args []string
	for line = strings.TrimSpace(line); line != ""; line = strings.TrimSpace(line) {
		if line[0] == '"' {
			quoted, err := strconv.QuotedPrefix(line)
			if err != nil {
				return nil, err
			}
			value, err := strconv.Unquote(quoted)
			if err != nil {
				return nil, err
			}
			line = line[len(quoted):]
			if line != "" && strings.TrimLeftFunc(line, unicode.IsSpace) == line {
				return nil, errors.New("между аргументами нужен пробел")
			}
			args = append(args, value)
			continue
		}

		end := strings.IndexFunc(line, unicode.IsSpace)
		if end == -1 {
			args = append(args, line)
			break
		}
		args = append(args, line[:end])
		line = line[end:]
	}
	return args, nil
}

func readCommands(item stored, help string, handle handler, input *bufio.Reader, out io.Writer) error {
	for {
		line, readErr := input.ReadString('\n')
		if readErr != nil && readErr != io.EOF {
			return readErr
		}

		args, err := splitCommand(line)
		if err != nil {
			fmt.Fprintln(out, "ERROR")
		} else if len(args) > 0 {
			switch {
			case args[0] == "exit" && len(args) == 1:
				return nil
			case args[0] == "help" && len(args) == 1:
				fmt.Fprintln(out, help)
				fmt.Fprintln(out, fileHelp)
			case args[0] == "save" || args[0] == "load":
				if !showResult(fileCommand(item, args), out) {
					fmt.Fprintln(out, "ERROR")
				}
			default:
				if !handle(args, out) {
					fmt.Fprintln(out, "ERROR")
				}
			}
		}

		if readErr == io.EOF {
			return nil
		}
	}
}

func fileCommand(item stored, args []string) bool {
	if len(args) != 3 || args[2] == "" {
		return false
	}

	var format structures.Format
	switch args[1] {
	case "text":
		format = structures.Text
	case "binary":
		format = structures.Binary
	default:
		return false
	}

	if args[0] == "save" {
		file, err := os.Create(args[2])
		if err != nil {
			return false
		}
		saveErr := item.Save(file, format)
		closeErr := file.Close()
		return saveErr == nil && closeErr == nil
	}

	file, err := os.Open(args[2])
	if err != nil {
		return false
	}
	defer file.Close()
	return item.Load(file, format) == nil
}

func showResult(ok bool, out io.Writer) bool {
	if ok {
		fmt.Fprintln(out, "OK")
	}
	return ok
}

func showAnswer(yes bool, out io.Writer) bool {
	if yes {
		fmt.Fprintln(out, "YES")
	} else {
		fmt.Fprintln(out, "NO")
	}
	return true
}
