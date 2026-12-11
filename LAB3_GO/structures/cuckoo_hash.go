package structures

import (
	"errors"
	"io"
	"math/rand"
)

type cuckooEntry struct {
	key   string
	value int
}

type CuckooHash struct {
	left, right         []*cuckooEntry
	leftSeed, rightSeed uint64
	random              *rand.Rand
	size, checks        int
	rebuilds            int
}

func NewCuckooHash(capacity int) *CuckooHash {
	if capacity < 1 {
		capacity = 1
	}
	table := &CuckooHash{random: rand.New(rand.NewSource(2026))}
	table.reset(capacity)
	return table
}

func (table *CuckooHash) reset(capacity int) {
	table.left = make([]*cuckooEntry, capacity)
	table.right = make([]*cuckooEntry, capacity)
	table.leftSeed = table.random.Uint64()
	table.rightSeed = table.random.Uint64()
}

func (table *CuckooHash) find(key string) **cuckooEntry {
	if len(table.left) == 0 {
		return nil
	}
	left := &table.left[hashKey(key, table.leftSeed)%uint64(len(table.left))]
	if *left != nil {
		table.checks++
		if (*left).key == key {
			return left
		}
	}
	right := &table.right[hashKey(key, table.rightSeed)%uint64(len(table.right))]
	if *right != nil {
		table.checks++
		if (*right).key == key {
			return right
		}
	}
	return nil
}

func (table *CuckooHash) Get(key string) (int, bool) {
	slot := table.find(key)
	if slot == nil {
		return 0, false
	}
	return (*slot).value, true
}

func (table *CuckooHash) Remove(key string) bool {
	slot := table.find(key)
	if slot == nil {
		return false
	}
	*slot = nil
	table.size--
	return true
}

func (table *CuckooHash) Set(key string, value int) {
	if len(table.left) == 0 {
		*table = *NewCuckooHash(8)
	}
	if slot := table.find(key); slot != nil {
		(*slot).value = value
		return
	}

	item := &cuckooEntry{key: key, value: value}
	table.size++
	if table.size > len(table.left)*3/4 {
		table.rebuild(item, len(table.left)*2)
	} else if remaining := table.place(item); remaining != nil {
		table.rebuild(remaining, len(table.left))
	}
}

// Каждое вытеснение переносит запись в её ячейку в другом массиве.
func (table *CuckooHash) place(item *cuckooEntry) *cuckooEntry {
	useLeft := true
	for attempt := 0; attempt < 64 && item != nil; attempt++ {
		slots := table.left
		seed := table.leftSeed
		if !useLeft {
			slots = table.right
			seed = table.rightSeed
		}
		index := hashKey(item.key, seed) % uint64(len(slots))
		item, slots[index] = slots[index], item
		useLeft = !useLeft
	}
	return item
}

func (table *CuckooHash) rebuild(remaining *cuckooEntry, capacity int) {
	// Собираем записи и ключ, который остался вне таблицы.
	items := make([]*cuckooEntry, 0, table.size)
	for _, slots := range [2][]*cuckooEntry{table.left, table.right} {
		for _, item := range slots {
			if item != nil {
				items = append(items, item)
			}
		}
	}
	items = append(items, remaining)
	for attempt := 1; ; attempt++ {
		table.reset(capacity)
		table.rebuilds++
		ok := true
		for _, item := range items {
			if table.place(item) != nil {
				ok = false
				break
			}
		}
		if ok {
			return
		}
		if attempt%3 == 0 {
			capacity *= 2
		}
	}
}

func (table *CuckooHash) Checks() int {
	return table.checks
}

func (table *CuckooHash) ResetChecks() {
	table.checks = 0
}

func (table *CuckooHash) Rebuilds() int {
	return table.rebuilds
}

func (table *CuckooHash) Len() int {
	return table.size
}

func (table *CuckooHash) Save(w io.Writer, format Format) error {
	data := snapshot{Kind: "cuckoo_hash"}
	for _, slots := range [2][]*cuckooEntry{table.left, table.right} {
		for _, entry := range slots {
			if entry != nil {
				data.Pairs = append(data.Pairs, pair{entry.key, entry.value})
			}
		}
	}
	return writeSnapshot(w, format, data)
}

func (table *CuckooHash) Load(r io.Reader, format Format) error {
	data, err := readSnapshot(r, format, "cuckoo_hash")
	if err != nil {
		return err
	}
	restored := NewCuckooHash(8)
	for _, p := range data.Pairs {
		if _, exists := restored.Get(p.Key); exists {
			return errors.New("ключ встречается в файле дважды")
		}
		restored.Set(p.Key, p.Value)
	}
	*table = *restored
	return nil
}
