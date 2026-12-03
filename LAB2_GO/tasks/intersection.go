package tasks

import (
	"bufio"
	"fmt"
	"io"
	"math"
	"strconv"

	"lab2/structures"
)

type numberGroup struct {
	members    *structures.Set               // То же множество, что используют команды SETADD и SET_AT.
	printOrder structures.SinglyList[string] // Порядок чисел для вывода.
}

func peekSymbol(input *bufio.Reader) (byte, error) {
	for {
		bytes, err := input.Peek(1)
		if err != nil {
			return 0, err
		}
		switch bytes[0] {
		case ' ', '\t', '\r', '\n', '\v', '\f':
			input.Discard(1)
		default:
			return bytes[0], nil
		}
	}
}

func readDelimiter(input *bufio.Reader) (byte, error) {
	symbol, err := peekSymbol(input)
	if err != nil {
		return 0, fmt.Errorf("ввод множеств не завершён")
	}
	input.Discard(1)
	return symbol, nil
}

func readNatural(input *bufio.Reader) (uint64, error) {
	symbol, err := peekSymbol(input)
	if err != nil || symbol < '0' || symbol > '9' {
		return 0, fmt.Errorf("ожидалось натуральное число")
	}

	var number uint64
	for err == nil && symbol >= '0' && symbol <= '9' {
		digit := uint64(symbol - '0')
		if number > (math.MaxUint64-digit)/10 {
			return 0, fmt.Errorf("слишком большое число в множестве")
		}
		number = number*10 + digit
		input.Discard(1)
		bytes, peekErr := input.Peek(1)
		err = peekErr
		if err == nil {
			symbol = bytes[0]
		}
	}
	return number, nil
}

func readGroup(input *bufio.Reader) (*numberGroup, error) {
	open, err := readDelimiter(input)
	if err != nil {
		return nil, err
	}
	if open != '{' {
		return nil, fmt.Errorf("ожидалась открывающая скобка {")
	}

	group := &numberGroup{members: structures.NewSet()}
	if next, _ := peekSymbol(input); next == '}' {
		input.Discard(1)
		return group, nil
	}
	for {
		number, err := readNatural(input)
		if err != nil {
			return nil, err
		}
		value := strconv.FormatUint(number, 10)
		if group.members.Add(value) {
			group.printOrder.PushBack(value)
		}
		delimiter, err := readDelimiter(input)
		if err != nil {
			return nil, err
		}
		if delimiter == '}' {
			return group, nil
		}
		if delimiter != ',' {
			return nil, fmt.Errorf("элементы должны разделяться запятыми")
		}
	}
}

func readGroups(input *bufio.Reader) (*structures.SinglyList[*numberGroup], error) {
	open, err := readDelimiter(input)
	if err != nil {
		return nil, err
	}
	if open != '{' {
		return nil, fmt.Errorf("формат: {{1,2},{2,3}}")
	}

	groups := &structures.SinglyList[*numberGroup]{}
	for {
		group, err := readGroup(input)
		if err != nil {
			return nil, err
		}
		groups.PushBack(group)
		delimiter, err := readDelimiter(input)
		if err != nil {
			return nil, err
		}
		if delimiter == '}' {
			break
		}
		if delimiter != ',' {
			return nil, fmt.Errorf("множества должны разделяться запятыми")
		}
	}
	if groups.First().Next == nil {
		return nil, fmt.Errorf("нужно хотя бы два множества")
	}
	return groups, nil
}

func printGroup(output io.Writer, group *numberGroup) {
	fmt.Fprint(output, "{")
	for node := group.printOrder.First(); node != nil; node = node.Next {
		fmt.Fprint(output, node.Value)
		if node.Next != nil {
			fmt.Fprint(output, ", ")
		}
	}
	fmt.Fprint(output, "}")
}

func RunIntersection(input *bufio.Reader, output io.Writer) error {
	groups, err := readGroups(input)
	if err != nil {
		return err
	}
	first := groups.First()
	bestLeft, bestRight := first.Value, first.Next.Value
	bestCount := 0
	for left := first; left != nil; left = left.Next {
		for right := left.Next; right != nil; right = right.Next {
			smaller := left.Value.members
			larger := right.Value.members
			if smaller.Len() > larger.Len() {
				smaller, larger = larger, smaller
			}
			count := smaller.CountCommon(larger)
			// При равенстве выбираем последнюю пару в порядке перебора.
			if count >= bestCount {
				bestCount, bestLeft, bestRight = count, left.Value, right.Value
			}
		}
	}
	fmt.Fprint(output, "{")
	printGroup(output, bestLeft)
	fmt.Fprint(output, ", ")
	printGroup(output, bestRight)
	fmt.Fprintf(output, "}, количество общих элементов: %d\nОбщие элементы:", bestCount)
	for node := bestLeft.printOrder.First(); node != nil; node = node.Next {
		if bestRight.members.Contains(node.Value) {
			fmt.Fprint(output, " ", node.Value)
		}
	}
	_, err = fmt.Fprintln(output)
	return err
}
