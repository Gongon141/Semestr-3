package structures

// Стек работает по принципу LIFO. Последний добавленный элемент снимается первым.
type StackNode struct {
	value string
	next  *StackNode
}

type Stack struct {
	top *StackNode
}

func (s *Stack) Push(value string) {
	s.top = &StackNode{value: value, next: s.top}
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
