package structures

type hashEntry[V any] struct {
	key   string
	value V
}

// Каждая ячейка хранит отдельный односвязный список пар «ключ, значение».
type ChainedHash[V any] struct {
	buckets []SinglyList[hashEntry[V]]
	count   int
	checks  int
}

func NewChainedHash[V any](capacity int) *ChainedHash[V] {
	if capacity < 1 {
		capacity = 1
	}
	return &ChainedHash[V]{buckets: make([]SinglyList[hashEntry[V]], capacity)}
}

func (table *ChainedHash[V]) index(key string) int {
	return int(hashKey(key, 0) % uint64(len(table.buckets)))
}

func (table *ChainedHash[V]) Get(key string) (V, bool) {
	for node := table.buckets[table.index(key)].First(); node != nil; node = node.Next {
		table.checks++
		if node.Value.key == key {
			return node.Value.value, true
		}
	}
	var zero V
	return zero, false
}

func (table *ChainedHash[V]) Set(key string, value V) {
	index := table.index(key)
	for node := table.buckets[index].First(); node != nil; node = node.Next {
		table.checks++
		if node.Value.key == key {
			node.Value.value = value
			return
		}
	}
	if table.count >= len(table.buckets)*3/4 {
		table.grow()
		index = table.index(key)
	}
	node := &SinglyNode[hashEntry[V]]{Value: hashEntry[V]{key: key, value: value}}
	table.buckets[index].attachFront(node)
	table.count++
}

func (table *ChainedHash[V]) grow() {
	old := table.buckets
	table.buckets = make([]SinglyList[hashEntry[V]], 2*len(old))
	// При смене размера для каждого узла вычисляем новый индекс.
	for i := range old {
		for old[i].First() != nil {
			node := old[i].detachAfter(nil)
			index := table.index(node.Value.key)
			table.buckets[index].attachFront(node)
		}
	}
}

func (table *ChainedHash[V]) Remove(key string) bool {
	bucket := &table.buckets[table.index(key)]
	var previous *SinglyNode[hashEntry[V]]
	for node := bucket.First(); node != nil; node = node.Next {
		table.checks++
		if node.Value.key == key {
			bucket.detachAfter(previous)
			table.count--
			return true
		}
		previous = node
	}
	return false
}

func (table *ChainedHash[V]) Len() int {
	return table.count
}

func (table *ChainedHash[V]) Checks() int {
	return table.checks
}

func (table *ChainedHash[V]) ResetChecks() {
	table.checks = 0
}
