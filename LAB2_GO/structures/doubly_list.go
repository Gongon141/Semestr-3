package structures

// DoublyNode знает и предыдущий, и следующий узел.
type DoublyNode struct {
	Value    string
	previous *DoublyNode
	next     *DoublyNode
}

type DoublyList struct {
	head *DoublyNode
	tail *DoublyNode
}

func (l *DoublyList) RemoveNode(node *DoublyNode) {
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
	node := &DoublyNode{Value: value, next: l.head}
	if l.head != nil {
		l.head.previous = node
	} else {
		l.tail = node
	}
	l.head = node
}

func (l *DoublyList) First() *DoublyNode {
	return l.head
}

func (l *DoublyList) Last() *DoublyNode {
	return l.tail
}
