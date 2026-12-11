package structures

import "io"

// Стек работает по принципу LIFO: последний вошёл, первый вышел.
type stackNode struct {
	value string
	next  *stackNode
}

type Stack struct {
	top *stackNode
}

func (s *Stack) Push(value string) {
	s.top = &stackNode{value: value, next: s.top}
}

func (s *Stack) Pop() (string, bool) {
	if s.top == nil {
		return "", false
	}
	value := s.top.value
	s.top = s.top.next
	return value, true
}

func (s *Stack) Peek() (string, bool) {
	if s.top == nil {
		return "", false
	}
	return s.top.value, true
}

// Values возвращает элементы в порядке обхода.
func (s *Stack) Values() []string {
	result := make([]string, 0)
	for node := s.top; node != nil; node = node.next {
		result = append(result, node.value)
	}
	return result
}

func (s *Stack) Save(w io.Writer, format Format) error {
	data := snapshot{Kind: "stack", Values: s.Values()}
	return writeSnapshot(w, format, data)
}

func (s *Stack) Load(r io.Reader, format Format) error {
	data, err := readSnapshot(r, format, "stack")
	if err != nil {
		return err
	}
	var restored Stack
	// В файле первой идёт вершина. Кладём элементы в обратном порядке.
	for i := len(data.Values) - 1; i >= 0; i-- {
		restored.Push(data.Values[i])
	}
	*s = restored
	return nil
}
