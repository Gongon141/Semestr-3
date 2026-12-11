package structures

import "io"

// Очередь работает по принципу FIFO: первый вошёл, первый вышел.
type queueNode struct {
	value string
	next  *queueNode
}

type Queue struct {
	first *queueNode
	last  *queueNode
}

func (q *Queue) Push(value string) {
	node := &queueNode{value: value}
	if q.last == nil {
		q.first = node
		q.last = node
		return
	}
	q.last.next = node
	q.last = node
}

func (q *Queue) Pop() (string, bool) {
	if q.first == nil {
		return "", false
	}
	value := q.first.value
	q.first = q.first.next
	if q.first == nil {
		q.last = nil
	}
	return value, true
}

func (q *Queue) Peek() (string, bool) {
	if q.first == nil {
		return "", false
	}
	return q.first.value, true
}

// Values возвращает элементы в порядке обхода.
func (q *Queue) Values() []string {
	result := make([]string, 0)
	for node := q.first; node != nil; node = node.next {
		result = append(result, node.value)
	}
	return result
}

func (q *Queue) Save(w io.Writer, format Format) error {
	data := snapshot{Kind: "queue", Values: q.Values()}
	return writeSnapshot(w, format, data)
}

func (q *Queue) Load(r io.Reader, format Format) error {
	data, err := readSnapshot(r, format, "queue")
	if err != nil {
		return err
	}
	var restored Queue
	for _, value := range data.Values {
		restored.Push(value)
	}
	*q = restored
	return nil
}
