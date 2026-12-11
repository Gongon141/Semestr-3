package structures

import (
	"github.com/stretchr/testify/require"
	"strconv"
	"testing"
)

func TestFullBinaryTree(t *testing.T) {
	var tree FullBinaryTree
	require.True(t, tree.IsFull())
	require.False(t, tree.Remove("нет"))
	tree.Insert("A")
	require.True(t, tree.AddChildren("A", "B", "C"))
	require.False(t, tree.AddChildren("A", "D", "E"))
	require.True(t, tree.IsFull())
	tree.Insert("D")
	require.False(t, tree.IsFull())
	for _, value := range []string{"E", "F", "G"} {
		tree.Insert(value)
	}
	require.True(t, tree.IsFull())
	// Удаляем внутренний узел B. Его дети D и E остаются на своих местах.
	require.True(t, tree.Remove("B"))
	require.Equal(t, "G", tree.root.left.value)
	require.Equal(t, "D", tree.root.left.left.value)
	require.Equal(t, "E", tree.root.left.right.value)
	require.False(t, tree.Contains("B"))
	for _, value := range []string{"A", "C", "D", "E", "F", "G"} {
		require.True(t, tree.Contains(value))
		require.True(t, tree.Remove(value))
	}
	require.Nil(t, tree.root)
}

type tableOperations interface {
	Get(string) (int, bool)
	Set(string, int)
	Remove(string) bool
	Len() int
}

func TestHashOperations(t *testing.T) {
	for name, table := range map[string]tableOperations{
		"chains": &ChainedHash{}, "cuckoo": &CuckooHash{},
	} {
		t.Run(name, func(t *testing.T) {
			_, exists := table.Get("ещё пусто")
			require.False(t, exists)
			require.False(t, table.Remove("нет"))
			for i := 0; i < 150; i++ {
				table.Set(strconv.Itoa(i), i)
			}
			table.Set("3", -10)
			require.Equal(t, 150, table.Len())
			for i := 0; i < 150; i++ {
				key := strconv.Itoa(i)
				value, ok := table.Get(key)
				require.True(t, ok)
				expected := i
				if i == 3 {
					expected = -10
				}
				require.Equal(t, expected, value)
				require.True(t, table.Remove(key))
				require.False(t, table.Remove(key))
			}
			require.Zero(t, table.Len())
		})
	}
}

func TestChainedCollision(t *testing.T) {
	h := NewChainedHash(8)
	var keys []string
	for i := 0; len(keys) < 3; i++ {
		key := strconv.Itoa(i)
		if h.index(key) == 0 {
			keys = append(keys, key)
		}
	}
	for i, key := range keys {
		h.Set(key, i)
	}
	require.True(t, h.Remove(keys[1]))
	for _, i := range []int{0, 2} {
		value, ok := h.Get(keys[i])
		require.True(t, ok)
		require.Equal(t, i, value)
	}
	require.NotNil(t, NewChainedHash(0))
}

func TestCuckooCycle(t *testing.T) {
	h := NewCuckooHash(8)
	var keys []string
	// Три ключа претендуют на одни и те же две ячейки.
	for i := 0; len(keys) < 3; i++ {
		key := strconv.Itoa(i)
		if hashKey(key, h.leftSeed)%8 == 0 && hashKey(key, h.rightSeed)%8 == 0 {
			keys = append(keys, key)
		}
	}
	for i, key := range keys {
		h.Set(key, i)
	}
	require.Positive(t, h.Rebuilds())
	h.ResetChecks()
	require.Zero(t, h.Checks())
	for i, key := range keys {
		value, ok := h.Get(key)
		require.True(t, ok)
		require.Equal(t, i, value)
	}
	require.Positive(t, h.Checks())
	require.NotNil(t, NewCuckooHash(0))
}
