package structures

import (
	"bytes"
	"io"
	"strconv"
	"testing"
)

// Результат записываем в переменную, чтобы компилятор сохранил измеряемый вызов.
var benchString string
var benchFound bool
var benchNumber int
var benchValues []string
var benchChained *ChainedHash
var benchCuckoo *CuckooHash

const benchSize = 100
const benchTreeSize = 31
const benchAdded = "new"

func filledArray(size int) *Array {
	a := &Array{}
	for i := 0; i < size; i++ {
		a.PushBack("value")
	}
	return a
}

func fillBenchmarkList(list listOperations, size int) {
	list.PushBack("first")
	for i := 2; i < size; i++ {
		list.PushBack("value")
	}
	list.PushBack("last")
}

func filledTree(size int) *FullBinaryTree {
	tree := &FullBinaryTree{}
	for i := 1; i <= size; i++ {
		tree.Insert(strconv.Itoa(i))
	}
	return tree
}

func fillBenchmarkHash(table tableOperations, size int) {
	for i := 0; i < size; i++ {
		table.Set(strconv.Itoa(i), i)
	}
}

func BenchmarkArrayGet(b *testing.B) {
	for _, size := range []int{100, 200} {
		b.Run(strconv.Itoa(size), func(b *testing.B) {
			a := filledArray(size)
			b.ResetTimer()
			for i := 0; i < b.N; i++ {
				benchString, benchFound = a.Get(size - 1)
			}
		})
	}
}

func BenchmarkListFind(b *testing.B) {
	for _, size := range []int{100, 1000, 10000} {
		for _, name := range []string{"singly", "doubly"} {
			b.Run(name+"/"+strconv.Itoa(size), func(b *testing.B) {
				var list listOperations = &SinglyList{}
				if name == "doubly" {
					list = &DoublyList{}
				}
				fillBenchmarkList(list, size)
				b.ResetTimer()
				for i := 0; i < b.N; i++ {
					benchFound = list.Contains("last")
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
	for _, size := range []int{31, 255, 1023} {
		b.Run(strconv.Itoa(size), func(b *testing.B) {
			tree := filledTree(size)
			key := strconv.Itoa(size)
			b.ResetTimer()
			for i := 0; i < b.N; i++ {
				benchFound = tree.Contains(key)
			}
		})
	}
}

func BenchmarkHashFind(b *testing.B) {
	for _, size := range []int{100, 1000, 10000} {
		for _, name := range []string{"chains", "cuckoo"} {
			b.Run(name+"/"+strconv.Itoa(size), func(b *testing.B) {
				var h tableOperations = NewChainedHash(8)
				if name == "cuckoo" {
					h = NewCuckooHash(8)
				}
				fillBenchmarkHash(h, size)
				key := strconv.Itoa(size / 2)
				b.ResetTimer()
				for i := 0; i < b.N; i++ {
					benchNumber, benchFound = h.Get(key)
				}
			})
		}
	}
}

type benchmarkSerializable interface {
	Save(io.Writer, Format) error
	Load(io.Reader, Format) error
}

type benchmarkList interface {
	listOperations
	benchmarkSerializable
	ReverseValues() []string
}

type benchmarkStackOrQueue interface {
	benchmarkSerializable
	Push(string)
	Pop() (string, bool)
	Peek() (string, bool)
	Values() []string
}

type benchmarkHash interface {
tableOperations
	benchmarkSerializable
}

// Для каждой изменяющей операции готовим отдельный объект.
// Таймер работает только на вызовах операций внутри партии.
func runPrepared[T any](b *testing.B, name string, prepare func() T, operation func(T) bool) {
	b.Run(name, func(b *testing.B) {
		const batchSize = 32
		var samples [batchSize]T
		var results [batchSize]bool

		b.StopTimer()
		b.ResetTimer()
		for done := 0; done < b.N; {
			count := min(batchSize, b.N-done)
			for i := 0; i < count; i++ {
				samples[i] = prepare()
			}

			b.StartTimer()
			for i := 0; i < count; i++ {
				results[i] = operation(samples[i])
			}
			b.StopTimer()

			for i := 0; i < count; i++ {
				if !results[i] {
					b.Fatal("операция не выполнена")
				}
			}
			done += count
		}
	})
}

func benchmarkFormats(b *testing.B, size int, source benchmarkSerializable, empty func() benchmarkSerializable) {
	type loadSample struct {
		container benchmarkSerializable
		input     *bytes.Reader
	}

	sizeLabel := "/" + strconv.Itoa(size)
	for _, format := range []Format{Text, Binary} {
		var saved bytes.Buffer
		if err := source.Save(&saved, format); err != nil {
			b.Fatal(err)
		}
		data := saved.Bytes()
		label := "/" + string(format) + sizeLabel

		runPrepared(b, "Save"+label, func() *bytes.Buffer {
			return &bytes.Buffer{}
		}, func(output *bytes.Buffer) bool {
			return source.Save(output, format) == nil
		})

		runPrepared(b, "Load"+label, func() loadSample {
			return loadSample{container: empty(), input: bytes.NewReader(data)}
		}, func(sample loadSample) bool {
			return sample.container.Load(sample.input, format) == nil
		})
	}
}

func BenchmarkArrayRead(b *testing.B) {
	a := filledArray(benchSize)
	b.Run("Len/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchNumber = a.Len()
		}
	})
	b.Run("Values/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchValues = a.Values()
		}
	})
}

func BenchmarkPreparedArray(b *testing.B) {
	prepare := func() *Array {
		return filledArray(benchSize)
	}

	runPrepared(b, "PushBack/100", prepare, func(a *Array) bool {
		return a.PushBack(benchAdded)
	})
	runPrepared(b, "Insert/100", prepare, func(a *Array) bool {
		return a.Insert(benchSize/2, benchAdded)
	})
	runPrepared(b, "Remove/100", prepare, func(a *Array) bool {
		return a.Remove(benchSize / 2)
	})
	runPrepared(b, "Set/100", prepare, func(a *Array) bool {
		return a.Set(benchSize/2, benchAdded)
	})
	benchmarkFormats(b, benchSize, prepare(), func() benchmarkSerializable {
		return &Array{}
	})
}

func BenchmarkListRead(b *testing.B) {
	b.Run("singly", func(b *testing.B) {
		benchmarkListRead(b, &SinglyList{})
	})
	b.Run("doubly", func(b *testing.B) {
		benchmarkListRead(b, &DoublyList{})
	})
}

func benchmarkListRead(b *testing.B, list benchmarkList) {
	fillBenchmarkList(list, benchSize)
	b.Run("Get/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchString, benchFound = list.Get(benchSize - 1)
		}
	})
	b.Run("Values/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchValues = list.Values()
		}
	})
	b.Run("ReverseValues/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchValues = list.ReverseValues()
		}
	})
}

func BenchmarkPreparedList(b *testing.B) {
	b.Run("singly", func(b *testing.B) {
		benchmarkListChanges(b, func() benchmarkList {
			return &SinglyList{}
		})
	})
	b.Run("doubly", func(b *testing.B) {
		benchmarkListChanges(b, func() benchmarkList {
			return &DoublyList{}
		})
	})
}

func benchmarkListChanges(b *testing.B, empty func() benchmarkList) {
	prepare := func() benchmarkList {
		list := empty()
		fillBenchmarkList(list, benchSize)
		return list
	}

	runPrepared(b, "PushFront/100", prepare, func(list benchmarkList) bool {
list.PushFront(benchAdded)
		return true
	})
	runPrepared(b, "PushBack/100", prepare, func(list benchmarkList) bool {
		list.PushBack(benchAdded)
		return true
	})
	runPrepared(b, "InsertBefore/100", prepare, func(list benchmarkList) bool {
		return list.InsertBefore("last", benchAdded)
	})
	runPrepared(b, "InsertAfter/100", prepare, func(list benchmarkList) bool {
		return list.InsertAfter("last", benchAdded)
	})
	runPrepared(b, "PopFront/100", prepare, func(list benchmarkList) bool {
		return list.PopFront()
	})
	runPrepared(b, "PopBack/100", prepare, func(list benchmarkList) bool {
		return list.PopBack()
	})
	runPrepared(b, "RemoveBefore/100", prepare, func(list benchmarkList) bool {
		return list.RemoveBefore("last")
	})
	runPrepared(b, "RemoveAfter/100", prepare, func(list benchmarkList) bool {
		return list.RemoveAfter("first")
	})
	runPrepared(b, "RemoveValue/100", prepare, func(list benchmarkList) bool {
		return list.RemoveValue("last")
	})

	benchmarkFormats(b, benchSize, prepare(), func() benchmarkSerializable {
		return empty()
	})
}

func fillBenchmarkStackOrQueue(container benchmarkStackOrQueue) {
	for i := 0; i < benchSize; i++ {
		container.Push("value")
	}
}

func BenchmarkStackQueueRead(b *testing.B) {
	b.Run("stack", func(b *testing.B) {
		benchmarkStackQueueRead(b, &Stack{})
	})
	b.Run("queue", func(b *testing.B) {
		benchmarkStackQueueRead(b, &Queue{})
	})
}

func benchmarkStackQueueRead(b *testing.B, container benchmarkStackOrQueue) {
	fillBenchmarkStackOrQueue(container)
	b.Run("Peek/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchString, benchFound = container.Peek()
		}
	})
	b.Run("Values/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchValues = container.Values()
		}
	})
}

func BenchmarkPreparedStackQueue(b *testing.B) {
	b.Run("stack", func(b *testing.B) {
		benchmarkStackQueueChanges(b, func() benchmarkStackOrQueue {
			return &Stack{}
		})
	})
	b.Run("queue", func(b *testing.B) {
		benchmarkStackQueueChanges(b, func() benchmarkStackOrQueue {
			return &Queue{}
		})
	})
}

func benchmarkStackQueueChanges(b *testing.B, empty func() benchmarkStackOrQueue) {
	prepare := func() benchmarkStackOrQueue {
		container := empty()
		fillBenchmarkStackOrQueue(container)
		return container
	}

	runPrepared(b, "Push/100", prepare, func(container benchmarkStackOrQueue) bool {
		container.Push(benchAdded)
		return true
	})
	runPrepared(b, "Pop/100", prepare, func(container benchmarkStackOrQueue) bool {
		var ok bool
		benchString, ok = container.Pop()
		return ok
	})

	benchmarkFormats(b, benchSize, prepare(), func() benchmarkSerializable {
		return empty()
	})
}

func BenchmarkTreeRead(b *testing.B) {
	tree := filledTree(benchTreeSize)
	b.Run("IsFull/31", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchFound = tree.IsFull()
		}
	})
}

func BenchmarkPreparedTree(b *testing.B) {
	prepare := func() *FullBinaryTree {
		return filledTree(benchTreeSize)
	}
	parent := strconv.Itoa(benchTreeSize)
	tree := prepare()

	runPrepared(b, "Insert/31", prepare, func(tree *FullBinaryTree) bool {
		tree.Insert(benchAdded)
		return true
	})
	runPrepared(b, "AddChildren/31", prepare, func(tree *FullBinaryTree) bool {
		return tree.AddChildren(parent, "left", "right")
	})
	runPrepared(b, "Remove/31", prepare, func(tree *FullBinaryTree) bool {
		return tree.Remove("2")
	})
	runPrepared(b, "Print/31", func() *bytes.Buffer {
		return &bytes.Buffer{}
	}, func(output *bytes.Buffer) bool {
		tree.Print(output)
		return output.Len() > 0
	})
	benchmarkFormats(b, benchTreeSize, tree, func() benchmarkSerializable {
		return &FullBinaryTree{}
	})
}

func BenchmarkHashConstructors(b *testing.B) {
	b.Run("chains/8", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchChained = NewChainedHash(8)
		}
	})
	b.Run("cuckoo/8", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchCuckoo = NewCuckooHash(8)
		}
	})
}

func BenchmarkHashRead(b *testing.B) {
	chains := NewChainedHash(8)
	fillBenchmarkHash(chains, benchSize)
	b.Run("chains/Len/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchNumber = chains.Len()
		}
	})

	cuckoo := filledCuckoo()
	cuckoo.Get("50")
	b.Run("cuckoo/Len/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchNumber = cuckoo.Len()
		}
	})
	b.Run("cuckoo/Checks/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchNumber = cuckoo.Checks()
		}
	})
	b.Run("cuckoo/Rebuilds/100", func(b *testing.B) {
		for i := 0; i < b.N; i++ {
			benchNumber = cuckoo.Rebuilds()
		}
	})
}

func filledCuckoo() *CuckooHash {
	table := NewCuckooHash(8)
	fillBenchmarkHash(table, benchSize)
	return table
}

func BenchmarkPreparedHash(b *testing.B) {
	b.Run("chains", func(b *testing.B) {
		benchmarkHashChanges(b, func() benchmarkHash {
			return NewChainedHash(8)
		})
	})
	b.Run("cuckoo", func(b *testing.B) {
		benchmarkHashChanges(b, func() benchmarkHash {
			return NewCuckooHash(8)
		})
		runPrepared(b, "ResetChecks/100", func() *CuckooHash {
			table := filledCuckoo()
			table.Get("50")
			return table
		}, func(table *CuckooHash) bool {
			table.ResetChecks()
			return true
		})
	})
}

func benchmarkHashChanges(b *testing.B, empty func() benchmarkHash) {
	prepare := func() benchmarkHash {
		table := empty()
		fillBenchmarkHash(table, benchSize)
		return table
	}
	key := strconv.Itoa(benchSize / 2)

	runPrepared(b, "Set/100", prepare, func(table benchmarkHash) bool {
		table.Set(benchAdded, -1)
		return true
	})
	runPrepared(b, "Remove/100", prepare, func(table benchmarkHash) bool {
		return table.Remove(key)
	})
	benchmarkFormats(b, benchSize, prepare(), func() benchmarkSerializable {
		return empty()
	})
}
