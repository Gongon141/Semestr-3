package structures

import (
	"strconv"
	"testing"
)

// Результат записываем в переменную, чтобы компилятор сохранил измеряемый вызов.
var benchString string
var benchFound bool
var benchNumber int

func BenchmarkArrayGet(b *testing.B) {
	for _, size := range []int{100, 200} {
		b.Run(strconv.Itoa(size), func(b *testing.B) {
			var a Array
			for i := 0; i < size; i++ {
				a.PushBack("значение")
			}
			b.ResetTimer()
			for i := 0; i < b.N; i++ {
				benchString, benchFound = a.Get(size - 1)
			}
		})
	}
}

func BenchmarkListFind(b *testing.B) {
	for _, size := range []int{100, 10000} {
		for _, name := range []string{"singly", "doubly"} {
			b.Run(name+"/"+strconv.Itoa(size), func(b *testing.B) {
				var list listOperations = &SinglyList{}
				if name == "doubly" {
					list = &DoublyList{}
				}
				for i := 1; i < size; i++ {
					list.PushBack("A")
				}
				list.PushBack("последний")
				b.ResetTimer()
				for i := 0; i < b.N; i++ {
					benchFound = list.Contains("последний")
				}
			})
		}
	}
}

func BenchmarkPushPop(b *testing.B) {
	b.Run("stack", func(b *testing.B) {
		var stack Stack
		for i := 0; i < b.N; i++ {
			stack.Push("A")
			benchString, benchFound = stack.Pop()
		}
	})
	b.Run("queue", func(b *testing.B) {
		var queue Queue
		for i := 0; i < b.N; i++ {
			queue.Push("A")
			benchString, benchFound = queue.Pop()
		}
	})
}

func BenchmarkTreeFind(b *testing.B) {
	for _, size := range []int{31, 1023} {
		b.Run(strconv.Itoa(size), func(b *testing.B) {
			var tree FullBinaryTree
			for i := 1; i <= size; i++ {
				tree.Insert(strconv.Itoa(i))
			}
			key := strconv.Itoa(size)
			b.ResetTimer()
			for i := 0; i < b.N; i++ {
				benchFound = tree.Contains(key)
			}
		})
	}
}

func BenchmarkHashFind(b *testing.B) {
	for _, size := range []int{100, 10000} {
		for _, name := range []string{"chains", "cuckoo"} {
			b.Run(name+"/"+strconv.Itoa(size), func(b *testing.B) {
				var h tableOperations = NewChainedHash(8)
				if name == "cuckoo" {
					h = NewCuckooHash(8)
				}
				for i := 0; i < size; i++ {
					h.Set(strconv.Itoa(i), i)
				}
				key := strconv.Itoa(size / 2)
				b.ResetTimer()
				for i := 0; i < b.N; i++ {
					benchNumber, benchFound = h.Get(key)
				}
			})
		}
	}
}
