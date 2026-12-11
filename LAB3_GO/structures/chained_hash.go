package structures

import (
	"errors"
	"io"
)

// Все пары с одинаковым индексом образуют односвязную цепочку.
type hashNode struct {
	entry pair
	next  *hashNode
}

type ChainedHash struct {
	buckets []*hashNode
	count   int
}

func NewChainedHash(capacity int) *ChainedHash {
	if capacity < 1 {
		capacity = 1
	}
	return &ChainedHash{buckets: make([]*hashNode, capacity)}
}

func (h *ChainedHash) index(key string) int {
	return int(hashKey(key, 0) % uint64(len(h.buckets)))
}

func (h *ChainedHash) Len() int {
	return h.count
}

func (h *ChainedHash) Get(key string) (int, bool) {
	if len(h.buckets) == 0 {
		return 0, false
	}
	for node := h.buckets[h.index(key)]; node != nil; node = node.next {
		if node.entry.Key == key {
			return node.entry.Value, true
		}
	}
	return 0, false
}

func (h *ChainedHash) Set(key string, value int) {
	if len(h.buckets) == 0 {
		h.buckets = make([]*hashNode, 8)
	}
	index := h.index(key)
	for node := h.buckets[index]; node != nil; node = node.next {
		if node.entry.Key == key {
			node.entry.Value = value
			return
		}
	}
	if h.count >= len(h.buckets)*3/4 {
		h.grow()
		index = h.index(key)
	}
	h.buckets[index] = &hashNode{entry: pair{key, value}, next: h.buckets[index]}
	h.count++
}

func (h *ChainedHash) grow() {
	old := h.buckets
	h.buckets = make([]*hashNode, len(old)*2)
	for _, head := range old {
		for node := head; node != nil; {
			next := node.next
			index := h.index(node.entry.Key)
			node.next = h.buckets[index]
			h.buckets[index] = node
			node = next
		}
	}
}

func (h *ChainedHash) Remove(key string) bool {
	if len(h.buckets) == 0 {
		return false
	}
	index := h.index(key)
	var previous *hashNode
	for node := h.buckets[index]; node != nil; node = node.next {
		if node.entry.Key == key {
			if previous == nil {
				h.buckets[index] = node.next
			} else {
				previous.next = node.next
			}
			h.count--
			return true
		}
		previous = node
	}
	return false
}

func (h *ChainedHash) Save(w io.Writer, format Format) error {
	data := snapshot{Kind: "chained_hash"}
	for _, head := range h.buckets {
		for node := head; node != nil; node = node.next {
			data.Pairs = append(data.Pairs, node.entry)
		}
	}
	return writeSnapshot(w, format, data)
}

func (h *ChainedHash) Load(r io.Reader, format Format) error {
	data, err := readSnapshot(r, format, "chained_hash")
	if err != nil {
		return err
	}
	restored := NewChainedHash(8)
	for _, p := range data.Pairs {
		if _, exists := restored.Get(p.Key); exists {
			return errors.New("ключ встречается в файле дважды")
		}
		restored.Set(p.Key, p.Value)
	}
	*h = *restored
	return nil
}
