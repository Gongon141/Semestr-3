package tasks

import (
	"bufio"
	"fmt"
	"io"
	"math"
	"strconv"
	"strings"

	"lab2/structures"
)

func RunPostfix(input *bufio.Reader, output io.Writer) error {
	var tokens []string
	for len(tokens) == 0 {
		line, err := input.ReadString('\n')
		if err != nil && err != io.EOF {
			return err
		}
		tokens = strings.Fields(line)
		if len(tokens) == 0 && err == io.EOF {
			return fmt.Errorf("выражение пустое")
		}
	}

	var stack structures.Stack
	if len(tokens) == 1 {
		if value, err := strconv.ParseInt(tokens[0], 10, 64); err == nil {
			stack.Push(strconv.FormatInt(value, 10))
		} else {
			// В компактной записи каждая цифра — отдельное число.
			for _, symbol := range tokens[0] {
				if err := applyToken(&stack, string(symbol)); err != nil {
					return err
				}
			}
		}
	} else {
		for _, token := range tokens {
			if err := applyToken(&stack, token); err != nil {
				return err
			}
		}
	}

	answer, ok := stack.Pop()
	_, hasMore := stack.Peek()
	if !ok || hasMore {
		return fmt.Errorf("выражение должно оставить ровно одно число")
	}
	_, err := fmt.Fprintln(output, answer)
	return err
}

func applyToken(stack *structures.Stack, token string) error {
	if value, err := strconv.ParseInt(token, 10, 64); err == nil {
		stack.Push(strconv.FormatInt(value, 10))
		return nil
	}
	if token != "+" && token != "-" && token != "*" && token != "/" {
		return fmt.Errorf("неизвестный операнд или операция: %s", token)
	}

	// Первым из стека достаём правый операнд, вторым — левый.
	rightText, hasRight := stack.Pop()
	leftText, hasLeft := stack.Pop()
	if !hasRight || !hasLeft {
		return fmt.Errorf("недостаточно операндов для %s", token)
	}
	left, _ := strconv.ParseInt(leftText, 10, 64)
	right, _ := strconv.ParseInt(rightText, 10, 64)
	value, err := calculate(left, right, token)
	if err != nil {
		return err
	}
	stack.Push(strconv.FormatInt(value, 10))
	return nil
}

func calculate(left, right int64, op string) (int64, error) {
	switch op {
	case "+":
		if !(right > 0 && left > math.MaxInt64-right || right < 0 && left < math.MinInt64-right) {
			return left + right, nil
		}
	case "-":
		if !(right < 0 && left > math.MaxInt64+right || right > 0 && left < math.MinInt64+right) {
			return left - right, nil
		}
	case "*":
		if right == 0 {
			return 0, nil
		}
		// MinInt64 / -1 тоже переполняется, поэтому выделяем этот случай.
		if left == math.MinInt64 && right == -1 {
			break
		}
		product := left * right
		if product/right == left {
			return product, nil
		}
	case "/":
		if right == 0 {
			return 0, fmt.Errorf("деление на ноль")
		}
		if left != math.MinInt64 || right != -1 {
			return left / right, nil
		}
	}
	return 0, fmt.Errorf("переполнение int64")
}
