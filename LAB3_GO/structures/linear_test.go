package structures

import (
	"github.com/stretchr/testify/require"
	"testing"
)

func TestArray(t *testing.T) {
	var a Array
	_, ok := a.Get(-1)
	require.False(t, ok)
	require.False(t, a.Remove(0))
	require.False(t, a.Set(0, "x"))
	require.False(t, a.Insert(1, "x"))

	require.True(t, a.PushBack("A"))
	require.True(t, a.Insert(0, "B"))
	require.True(t, a.Set(1, "C"))
	require.Equal(t, []string{"B", "C"}, a.Values())
	require.True(t, a.Remove(0))
	value, ok := a.Get(0)
	require.True(t, ok)
	require.Equal(t, "C", value)

	for a.Len() < maxArraySize {
		require.True(t, a.PushBack("ещё"))
	}
	require.False(t, a.PushBack("переполнение"))
	require.False(t, a.Insert(0, "переполнение"))
}

type listOperations interface {
	PushFront(string)
	PushBack(string)
	PopFront() bool
	PopBack() bool
	InsertBefore(string, string) bool
	InsertAfter(string, string) bool
	RemoveBefore(string) bool
	RemoveAfter(string) bool
	RemoveValue(string) bool
	Get(int) (string, bool)
	Contains(string) bool
	Values() []string
}

func TestLists(t *testing.T) {
	for name, list := range map[string]listOperations{
		"singly": &SinglyList{},
		"doubly": &DoublyList{},
	} {
		t.Run(name, func(t *testing.T) {
			require.False(t, list.PopBack())
			require.False(t, list.PopFront())
			require.False(t, list.RemoveValue("Z"))
			require.False(t, list.InsertBefore("Z", "Q"))
			require.False(t, list.InsertAfter("Z", "Q"))

			list.PushBack("B")
			list.PushFront("A")
			require.True(t, list.InsertAfter("B", "D"))
			require.True(t, list.InsertBefore("D", "C"))
			require.True(t, list.InsertBefore("A", "0"))
			require.True(t, list.InsertAfter("A", "+"))
			require.Equal(t, []string{"0", "A", "+", "B", "C", "D"}, list.Values())
			value, ok := list.Get(4)
			require.True(t, ok)
			require.Equal(t, "C", value)
			_, ok = list.Get(-1)
			require.False(t, ok)
			_, ok = list.Get(6)
			require.False(t, ok)
			require.True(t, list.Contains("A"))

			require.False(t, list.RemoveBefore("0"))
			require.False(t, list.RemoveAfter("D"))
			require.False(t, list.RemoveBefore("Z"))
			require.False(t, list.InsertBefore("Z", "?"))
			require.False(t, list.RemoveValue("Z"))
			require.True(t, list.RemoveBefore("A"))
			require.True(t, list.RemoveBefore("B"))
			require.True(t, list.RemoveAfter("C"))
			require.True(t, list.RemoveValue("C"))
			require.Equal(t, []string{"A", "B"}, list.Values())

			list.PushBack("C")
			require.True(t, list.PopBack())
			require.True(t, list.RemoveValue("A"))
			require.True(t, list.PopBack())
			list.PushFront("новый")
			require.True(t, list.PopFront())
			require.Empty(t, list.Values())
		})
	}
}

func TestBackwardLinks(t *testing.T) {
	var list DoublyList
	list.PushFront("2")
	list.PushFront("1")
	list.PushBack("3")
	require.True(t, list.RemoveValue("2"))
	require.Equal(t, []string{"3", "1"}, list.ReverseValues())
}

func TestQueueAndStack(t *testing.T) {
	var q Queue
	var s Stack
	for _, value := range []string{"A", "B", "C"} {
		q.Push(value)
		s.Push(value)
	}
	for i, first := range []string{"A", "B", "C"} {
		last := []string{"C", "B", "A"}[i]
		top, ok := s.Peek()
		require.True(t, ok)
		require.Equal(t, last, top)
		front, ok := q.Peek()
		require.True(t, ok)
		require.Equal(t, first, front)
		top, ok = s.Pop()
		require.True(t, ok)
		require.Equal(t, last, top)
		front, ok = q.Pop()
		require.True(t, ok)
		require.Equal(t, first, front)
	}
	_, ok := q.Pop()
	require.False(t, ok)
	_, ok = q.Peek()
	require.False(t, ok)
	_, ok = s.Pop()
	require.False(t, ok)
	_, ok = s.Peek()
	require.False(t, ok)
	q.Push("после очистки")
	require.Equal(t, []string{"после очистки"}, q.Values())
}
