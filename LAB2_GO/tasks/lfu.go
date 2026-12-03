package tasks

import (
	"fmt"
	"io"
	"math"
	"strconv"
	"strings"

	"lab2/structures"
)

type cacheEntry struct {
	value     string
	frequency int
	position  *structures.DoublyNode
}

type lfuCache struct {
	capacity       int
	minFrequency   int
	entries        *structures.ChainedHash[*cacheEntry]
	frequencyLists *structures.ChainedHash[*structures.DoublyList]
}

func newLFU(capacity int) *lfuCache {
	return &lfuCache{
		capacity:       capacity,
		entries:        structures.NewChainedHash[*cacheEntry](8),
		frequencyLists: structures.NewChainedHash[*structures.DoublyList](8),
	}
}

func (cache *lfuCache) getOrCreateList(frequency string) *structures.DoublyList {
	list, found := cache.frequencyLists.Get(frequency)
	if !found {
		list = &structures.DoublyList{}
		cache.frequencyLists.Set(frequency, list)
	}
	return list
}

func (cache *lfuCache) recordUse(key string, entry *cacheEntry) {
	// После обращения ключ перемещается в список следующей частоты.
	oldFrequency := strconv.Itoa(entry.frequency)
	nextFrequency := entry.frequency + 1
	nextList := cache.getOrCreateList(strconv.Itoa(nextFrequency))
	nextList.PushFront(key)

	oldList, _ := cache.frequencyLists.Get(oldFrequency)
	oldList.RemoveNode(entry.position)
	if oldList.First() == nil {
		cache.frequencyLists.Remove(oldFrequency)
		if cache.minFrequency == entry.frequency {
			cache.minFrequency = nextFrequency
		}
	}
	entry.frequency = nextFrequency
	entry.position = nextList.First()
}

func (cache *lfuCache) evict() {
	// Хвост списка минимальной частоты хранит самый давний ключ этой группы.
	frequency := strconv.Itoa(cache.minFrequency)
	list, _ := cache.frequencyLists.Get(frequency)
	oldest := list.Last()
	cache.entries.Remove(oldest.Value)
	list.RemoveNode(oldest)
	if list.First() == nil {
		cache.frequencyLists.Remove(frequency)
	}
}

func (cache *lfuCache) get(key string) (string, bool) {
	entry, found := cache.entries.Get(key)
	if !found {
		return "", false
	}
	cache.recordUse(key, entry)
	return entry.value, true
}

func (cache *lfuCache) set(key, value string) {
	if cache.capacity == 0 {
		return
	}
	if entry, found := cache.entries.Get(key); found {
		entry.value = value
		cache.recordUse(key, entry)
		return
	}
	if cache.entries.Len() == cache.capacity {
		cache.evict()
	}

	list := cache.getOrCreateList("1")
	list.PushFront(key)
	cache.entries.Set(key, &cacheEntry{value: value, frequency: 1, position: list.First()})
	cache.minFrequency = 1
}

func RunCache(input io.Reader, output io.Writer, liveOutput io.Writer) error {
	capacity, capacityErr := readInteger(input)
	count, countErr := readInteger(input)
	if capacityErr != nil || countErr != nil || capacity < 0 || count < 0 ||
		capacity > math.MaxInt32 || count > math.MaxInt32 {
		return fmt.Errorf("укажи ёмкость кэша и количество команд")
	}
	cache := newLFU(int(capacity))
	var answers strings.Builder
	for index := int64(0); index < count; index++ {
		var command, key string
		if _, err := fmt.Fscan(input, &command, &key); err != nil {
			return fmt.Errorf("неполная команда кэша")
		}
		if command == "SET" {
			var value string
			if _, err := fmt.Fscan(input, &value); err != nil {
				return fmt.Errorf("укажи значение для SET")
			}
			cache.set(key, value)
		} else if command == "GET" {
			value, found := cache.get(key)
			if !found {
				value = "-1"
			}
			if liveOutput != nil {
				fmt.Fprintf(liveOutput, "GET %s -> %s\n", key, value)
			}
			if answers.Len() > 0 {
				answers.WriteByte(' ')
			}
			answers.WriteString(value)
		} else {
			return fmt.Errorf("неизвестная команда %s", command)
		}
	}
	_, err := fmt.Fprintln(output, answers.String())
	return err
}
