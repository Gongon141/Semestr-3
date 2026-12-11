package structures

import (
	"io"
	"slices"
)

// singlyNode — узел односвязного списка.
type singlyNode struct {
	value string
	next  *singlyNode
}

// SinglyList хранит указатели на первый и последний узлы.
type SinglyList struct {
	head *singlyNode
	tail *singlyNode
}

func (l *SinglyList) findNode(value string) *singlyNode {
	for current := l.head; current != nil; current = current.next {
		if current.value == value {
			return current
		}
	}
	return nil
}

func (l *SinglyList) PushFront(value string) {
	node := &singlyNode{value: value, next: l.head}
	l.head = node
	if l.tail == nil {
		l.tail = node
	}
}

func (l *SinglyList) PushBack(value string) {
	node := &singlyNode{value: value}
	if l.tail == nil {
		l.head = node
		l.tail = node
		return
	}
	l.tail.next = node
	l.tail = node
}

func (l *SinglyList) InsertBefore(key, value string) bool {
	if l.head == nil {
		return false
	}
	if l.head.value == key {
		l.PushFront(value)
		return true
	}

	// Ищем узел, который находится перед key.
	for current := l.head; current.next != nil; current = current.next {
		if current.next.value == key {
			current.next = &singlyNode{value: value, next: current.next}
			return true
		}
	}
	return false
}

func (l *SinglyList) InsertAfter(key, value string) bool {
	node := l.findNode(key)
	if node == nil {
		return false
	}

	newNode := &singlyNode{value: value, next: node.next}
	node.next = newNode
	if node == l.tail {
		l.tail = newNode
	}
	return true
}

func (l *SinglyList) PopFront() bool {
	if l.head == nil {
		return false
	}
	l.head = l.head.next
	if l.head == nil {
		l.tail = nil
	}
	return true
}

func (l *SinglyList) PopBack() bool {
	if l.head == nil {
		return false
	}
	if l.head == l.tail {
		return l.PopFront()
	}

	// У узла нет ссылки назад, поэтому ищем предпоследний узел.
	current := l.head
	for current.next != l.tail {
		current = current.next
	}
	l.tail = current
	l.tail.next = nil
	return true
}

func (l *SinglyList) RemoveBefore(key string) bool {
	if l.head == nil || l.head.value == key {
		return false
	}
	if l.head.next != nil && l.head.next.value == key {
		return l.PopFront()
	}

	for current := l.head; current.next != nil && current.next.next != nil; current = current.next {
		if current.next.next.value == key {
			current.next = current.next.next
			return true
		}
	}
	return false
}

func (l *SinglyList) RemoveAfter(key string) bool {
	node := l.findNode(key)
	if node == nil || node.next == nil {
		return false
	}
	if node.next == l.tail {
		l.tail = node
	}
	node.next = node.next.next
	return true
}

func (l *SinglyList) RemoveValue(value string) bool {
	if l.head == nil {
		return false
	}
	if l.head.value == value {
		return l.PopFront()
	}

	for current := l.head; current.next != nil; current = current.next {
		if current.next.value == value {
			if current.next == l.tail {
				l.tail = current
			}
			current.next = current.next.next
			return true
		}
	}
	return false
}

func (l *SinglyList) Get(index int) (string, bool) {
	if index < 0 {
		return "", false
	}
	// Считаем позиции от головы списка.
	current := l.head
	for current != nil && index > 0 {
		current = current.next
		index--
	}
	if current == nil {
		return "", false
	}
	return current.value, true
}

func (l *SinglyList) Contains(value string) bool {
	return l.findNode(value) != nil
}

// Values возвращает элементы в порядке обхода.
func (l *SinglyList) Values() []string {
	result := make([]string, 0)
	for node := l.head; node != nil; node = node.next {
		result = append(result, node.value)
	}
	return result
}

func (l *SinglyList) ReverseValues() []string {
	values := l.Values()
	slices.Reverse(values)
	return values
}

func (l *SinglyList) Save(w io.Writer, format Format) error {
	data := snapshot{Kind: "singly_list", Values: l.Values()}
	return writeSnapshot(w, format, data)
}

func (l *SinglyList) Load(r io.Reader, format Format) error {
	data, err := readSnapshot(r, format, "singly_list")
	if err != nil {
		return err
	}
	var restored SinglyList
	for _, value := range data.Values {
		restored.PushBack(value)
	}
	*l = restored
	return nil
}
