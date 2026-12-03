package structures

// В каждой ячейке множества лежит односвязный список строк.
type Set struct {
	buckets []SinglyList[string]
	count   int
}

func NewSet() *Set {
	return &Set{buckets: make([]SinglyList[string], 8)}
}

func (set *Set) Contains(value string) bool {
	index := hashKey(value, 0) % uint64(len(set.buckets))
	return containsValue(&set.buckets[index], value)
}

// Add возвращает true, если элемент появился впервые.
func (set *Set) Add(value string) bool {
	if set.Contains(value) {
		return false
	}
	if set.count >= len(set.buckets)*3/4 {
		set.grow()
	}
	index := hashKey(value, 0) % uint64(len(set.buckets))
	set.buckets[index].PushFront(value)
	set.count++
	return true
}

func (set *Set) Remove(value string) bool {
	index := hashKey(value, 0) % uint64(len(set.buckets))
	if !removeValue(&set.buckets[index], value) {
		return false
	}
	set.count--
	return true
}

func (set *Set) Len() int {
	return set.count
}

func (set *Set) CountCommon(other *Set) int {
	count := 0
	// Обходим элементы этого множества и проверяем их наличие в другом.
	for i := range set.buckets {
		for node := set.buckets[i].First(); node != nil; node = node.Next {
			if other.Contains(node.Value) {
				count++
			}
		}
	}
	return count
}

func (set *Set) grow() {
	old := set.buckets
	set.buckets = make([]SinglyList[string], len(old)*2)
	// После расширения у значения может поменяться номер ячейки.
	for i := range old {
		for old[i].First() != nil {
			node := old[i].detachAfter(nil)
			index := hashKey(node.Value, 0) % uint64(len(set.buckets))
			set.buckets[index].attachFront(node)
		}
	}
}
