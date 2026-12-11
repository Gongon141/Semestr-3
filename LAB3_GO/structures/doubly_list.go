package structures

import "io"

// doublyNode знает и предыдущий, и следующий узел.
type doublyNode struct {
	value    string
	previous *doublyNode
	next     *doublyNode
}

type DoublyList struct {
	head *doublyNode
	tail *doublyNode
}

func (l *DoublyList) findNode(value string) *doublyNode {
	for current := l.head; current != nil; current = current.next {
		if current.value == value {
			return current
		}
	}
	return nil
}

func (l *DoublyList) removeNode(node *doublyNode) {
	// Соседи удаляемого узла начинают указывать друг на друга.
	if node.previous == nil {
		l.head = node.next
	} else {
		node.previous.next = node.next
	}

	if node.next == nil {
		l.tail = node.previous
	} else {
		node.next.previous = node.previous
	}
}

func (l *DoublyList) PushFront(value string) {
	node := &doublyNode{value: value, next: l.head}
	if l.head != nil {
		l.head.previous = node
	} else {
		l.tail = node
	}
	l.head = node
}

func (l *DoublyList) PushBack(value string) {
	node := &doublyNode{value: value, previous: l.tail}
	if l.tail != nil {
		l.tail.next = node
	} else {
		l.head = node
	}
	l.tail = node
}

func (l *DoublyList) InsertBefore(key, value string) bool {
	node := l.findNode(key)
	if node == nil {
		return false
	}
	if node == l.head {
		l.PushFront(value)
		return true
	}

	newNode := &doublyNode{value: value, previous: node.previous, next: node}
	node.previous.next = newNode
	node.previous = newNode
	return true
}

func (l *DoublyList) InsertAfter(key, value string) bool {
	node := l.findNode(key)
	if node == nil {
		return false
	}
	if node == l.tail {
		l.PushBack(value)
		return true
	}

	newNode := &doublyNode{value: value, previous: node, next: node.next}
	node.next.previous = newNode
	node.next = newNode
	return true
}

func (l *DoublyList) PopFront() bool {
	if l.head == nil {
		return false
	}
	l.removeNode(l.head)
	return true
}

func (l *DoublyList) PopBack() bool {
	if l.tail == nil {
		return false
	}
	// Благодаря previous удаление хвоста выполняется за O(1).
	l.removeNode(l.tail)
	return true
}

func (l *DoublyList) RemoveBefore(key string) bool {
	node := l.findNode(key)
	if node == nil || node.previous == nil {
		return false
	}
	l.removeNode(node.previous)
	return true
}

func (l *DoublyList) RemoveAfter(key string) bool {
	node := l.findNode(key)
	if node == nil || node.next == nil {
		return false
	}
	l.removeNode(node.next)
	return true
}

func (l *DoublyList) RemoveValue(value string) bool {
	node := l.findNode(value)
	if node == nil {
		return false
	}
	l.removeNode(node)
	return true
}

func (l *DoublyList) Get(index int) (string, bool) {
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

func (l *DoublyList) Contains(value string) bool {
	return l.findNode(value) != nil
}

// Values возвращает элементы в порядке обхода.
func (l *DoublyList) Values() []string {
	result := make([]string, 0)
	for node := l.head; node != nil; node = node.next {
		result = append(result, node.value)
	}
	return result
}

func (l *DoublyList) ReverseValues() []string {
	result := make([]string, 0)
	for node := l.tail; node != nil; node = node.previous {
		result = append(result, node.value)
	}
	return result
}

func (l *DoublyList) Save(w io.Writer, format Format) error {
	data := snapshot{Kind: "doubly_list", Values: l.Values()}
	return writeSnapshot(w, format, data)
}

func (l *DoublyList) Load(r io.Reader, format Format) error {
	data, err := readSnapshot(r, format, "doubly_list")
	if err != nil {
		return err
	}
	var restored DoublyList
	for _, value := range data.Values {
		restored.PushBack(value)
	}
	*l = restored
	return nil
}
