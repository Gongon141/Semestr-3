package structures

// Узел хранит значение и ссылку на следующий элемент.
type SinglyNode[T any] struct {
	Value T
	Next  *SinglyNode[T]
}

type SinglyList[T any] struct {
	head *SinglyNode[T]
	tail *SinglyNode[T]
}

func (list *SinglyList[T]) First() *SinglyNode[T] {
	return list.head
}

func (list *SinglyList[T]) PushBack(value T) {
	node := &SinglyNode[T]{Value: value}
	if list.tail == nil {
		list.head = node
	} else {
		list.tail.Next = node
	}
	list.tail = node
}

func (list *SinglyList[T]) PushFront(value T) {
	list.attachFront(&SinglyNode[T]{Value: value})
}

// Значения строк можно сравнить напрямую в списке.
func containsValue[T comparable](list *SinglyList[T], value T) bool {
	for node := list.First(); node != nil; node = node.Next {
		if node.Value == value {
			return true
		}
	}
	return false
}

func removeValue[T comparable](list *SinglyList[T], value T) bool {
	var previous *SinglyNode[T]
	for node := list.First(); node != nil; node = node.Next {
		if node.Value == value {
			list.detachAfter(previous)
			return true
		}
		previous = node
	}
	return false
}

// Переносим готовый узел в начало списка при расширении таблицы.
func (list *SinglyList[T]) attachFront(node *SinglyNode[T]) {
	node.Next = list.head
	list.head = node
	if list.tail == nil {
		list.tail = node
	}
}

// При previous == nil снимаем голову списка.
func (list *SinglyList[T]) detachAfter(previous *SinglyNode[T]) *SinglyNode[T] {
	node := list.head
	if previous != nil {
		node = previous.Next
	}
	if node == nil {
		return nil
	}

	if previous == nil {
		list.head = node.Next
	} else {
		previous.Next = node.Next
	}
	if node == list.tail {
		list.tail = previous
	}
	node.Next = nil
	return node
}
