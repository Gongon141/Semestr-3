package console

import (
	"bufio"
	"fmt"
	"io"
	"strconv"

	"lab3/structures"
)

func printValues(values []string, start, end string, out io.Writer) {
	fmt.Fprint(out, start)
	for _, value := range values {
		fmt.Fprintf(out, "%s ", value)
	}
	fmt.Fprintln(out, end)
}

func showValue(value string, ok bool, out io.Writer) bool {
	if ok {
		fmt.Fprintln(out, value)
	}
	return ok
}

func arrayCommand(array *structures.Array, args []string, out io.Writer) bool {
	switch args[0] {
	case "print":
		if len(args) != 1 {
			return false
		}
		printValues(array.Values(), "[ ", "]", out)
	case "size":
		if len(args) != 1 {
			return false
		}
		fmt.Fprintln(out, array.Len())
	case "push":
		return len(args) == 2 && showResult(array.PushBack(args[1]), out)
	case "get", "remove", "insert", "set":
		return arrayAt(array, args, out)
	default:
		return false
	}
	return true
}

func arrayAt(array *structures.Array, args []string, out io.Writer) bool {
	count := 2
	if args[0] == "insert" || args[0] == "set" {
		count = 3
	}
	if len(args) != count {
		return false
	}

	index, err := strconv.Atoi(args[1])
	if err != nil {
		return false
	}
	switch args[0] {
	case "insert":
		return showResult(array.Insert(index, args[2]), out)
	case "set":
		return showResult(array.Set(index, args[2]), out)
	case "remove":
		return showResult(array.Remove(index), out)
	default:
		value, ok := array.Get(index)
		return showValue(value, ok, out)
	}
}

type list interface {
	stored
	PushBack(string)
	PushFront(string)
	InsertBefore(string, string) bool
	InsertAfter(string, string) bool
	PopFront() bool
	PopBack() bool
	RemoveValue(string) bool
	RemoveBefore(string) bool
	RemoveAfter(string) bool
	Get(int) (string, bool)
	Contains(string) bool
	Values() []string
	ReverseValues() []string
}

func runList(item list, input *bufio.Reader, out io.Writer) error {
	return readCommands(item, listHelp, func(args []string, output io.Writer) bool {
		return listCommand(item, args, output)
	}, input, out)
}

func listCommand(item list, args []string, out io.Writer) bool {
	switch len(args) {
	case 1:
		switch args[0] {
		case "print":
			printValues(item.Values(), "[ ", "]", out)
		case "reverse":
			printValues(item.ReverseValues(), "[ ", "]", out)
		case "popfront":
			return showResult(item.PopFront(), out)
		case "popback":
			return showResult(item.PopBack(), out)
		default:
			return false
		}
	case 2:
		return listValueCommand(item, args[0], args[1], out)
	case 3:
		if args[0] == "before" {
			return showResult(item.InsertBefore(args[1], args[2]), out)
		}
		if args[0] == "after" {
			return showResult(item.InsertAfter(args[1], args[2]), out)
		}
		return false
	default:
		return false
	}
	return true
}

func listValueCommand(item list, command, value string, out io.Writer) bool {
	switch command {
	case "pushfront":
		item.PushFront(value)
	case "pushback":
		item.PushBack(value)
	case "contains":
		return showAnswer(item.Contains(value), out)
	case "remove":
		return showResult(item.RemoveValue(value), out)
	case "removebefore":
		return showResult(item.RemoveBefore(value), out)
	case "removeafter":
		return showResult(item.RemoveAfter(value), out)
	case "get":
		index, err := strconv.Atoi(value)
		if err != nil {
			return false
		}
		result, ok := item.Get(index)
		return showValue(result, ok, out)
	default:
		return false
	}
	return showResult(true, out)
}

type linear interface {
	stored
	Push(string)
	Pop() (string, bool)
	Peek() (string, bool)
	Values() []string
}

func runLinear(item linear, start, end string, input *bufio.Reader, out io.Writer) error {
	return readCommands(item, linearHelp, func(args []string, output io.Writer) bool {
		if args[0] == "push" && len(args) == 2 {
			item.Push(args[1])
			return showResult(true, output)
		}
		if len(args) != 1 {
			return false
		}
		switch args[0] {
		case "print":
			printValues(item.Values(), start, end, output)
			return true
		case "pop":
			value, ok := item.Pop()
			return showValue(value, ok, output)
		case "peek":
			value, ok := item.Peek()
			return showValue(value, ok, output)
		default:
			return false
		}
	}, input, out)
}

func treeCommand(tree *structures.FullBinaryTree, args []string, out io.Writer) bool {
	switch args[0] {
	case "print":
		if len(args) != 1 {
			return false
		}
		tree.Print(out)
		return true
	case "full":
		return len(args) == 1 && showAnswer(tree.IsFull(), out)
	case "children":
		return len(args) == 4 && showResult(tree.AddChildren(args[1], args[2], args[3]), out)
	}

	if len(args) != 2 {
		return false
	}
	switch args[0] {
	case "insert":
		tree.Insert(args[1])
		return showResult(true, out)
	case "remove":
		return showResult(tree.Remove(args[1]), out)
	case "contains":
		return showAnswer(tree.Contains(args[1]), out)
	default:
		return false
	}
}

type table interface {
	stored
	Set(string, int)
	Get(string) (int, bool)
	Remove(string) bool
	Len() int
}

func runHash(item table, input *bufio.Reader, out io.Writer) error {
	return readCommands(item, hashHelp, func(args []string, output io.Writer) bool {
		return hashCommand(item, args, output)
	}, input, out)
}

func hashCommand(item table, args []string, out io.Writer) bool {
	switch args[0] {
	case "size":
		if len(args) != 1 {
			return false
		}
		fmt.Fprintln(out, item.Len())
	case "set":
		if len(args) != 3 {
			return false
		}
		value, err := strconv.Atoi(args[2])
		if err != nil {
			return false
		}
		item.Set(args[1], value)
		return showResult(true, out)
	case "get":
		if len(args) != 2 {
			return false
		}
		value, ok := item.Get(args[1])
		if ok {
			fmt.Fprintln(out, value)
		} else {
			fmt.Fprintln(out, "NOT FOUND")
		}
	case "remove":
		return len(args) == 2 && showResult(item.Remove(args[1]), out)
	default:
		return false
	}
	return true
}
