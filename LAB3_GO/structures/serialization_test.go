package structures

import (
	"bytes"
	"errors"
	"github.com/stretchr/testify/require"
	"io"
	"strings"
	"testing"
)

type sequence interface {
	Values() []string
	Save(io.Writer, Format) error
	Load(io.Reader, Format) error
}

func TestSequenceFiles(t *testing.T) {
	var a Array
	var single SinglyList
	var double DoublyList
	var q Queue
	var s Stack
	values := []string{"", "с пробелом", "кавычка \"", "\n", "#", "\x00"}
	for _, value := range values {
		a.PushBack(value)
		single.PushBack(value)
		double.PushBack(value)
		q.Push(value)
		s.Push(value)
	}
	for _, format := range []Format{Text, Binary} {
		for _, item := range []struct {
			name             string
			source, restored sequence
		}{
			{"array", &a, &Array{}},
			{"singly", &single, &SinglyList{}},
			{"doubly", &double, &DoublyList{}},
			{"queue", &q, &Queue{}},
			{"stack", &s, &Stack{}},
		} {
			t.Run(item.name+"/"+string(format), func(t *testing.T) {
				var file bytes.Buffer
				require.NoError(t, item.source.Save(&file, format))
				saved := file.Bytes()
				require.NoError(t, item.restored.Load(bytes.NewReader(saved), format))
				require.Equal(t, item.source.Values(), item.restored.Values())
				require.Error(t, item.restored.Load(bytes.NewReader(saved[:len(saved)/2]), format))
				require.Equal(t, item.source.Values(), item.restored.Values())
			})
		}
	}
}

func TestTreeFiles(t *testing.T) {
	var tree FullBinaryTree
	for _, format := range []Format{Text, Binary} {
		var file bytes.Buffer
		var restored FullBinaryTree
		require.NoError(t, tree.Save(&file, format))
		require.NoError(t, restored.Load(&file, format))
		require.Nil(t, restored.root)

		tree.Insert("#")
		tree.AddChildren("#", "", "право")
		tree.AddChildren("право", "слева", "справа")
		require.NoError(t, tree.Save(&file, format))
		require.NoError(t, restored.Load(&file, format))
		require.Equal(t, tree.root, restored.root)
		require.NoError(t, tree.Save(&file, format))
		damaged := file.Bytes()[:file.Len()/2]
		require.Error(t, restored.Load(bytes.NewReader(damaged), format))
		require.Equal(t, tree.root, restored.root)
		tree = FullBinaryTree{}
	}
}

type storedTable interface {
	tableOperations
	Save(io.Writer, Format) error
	Load(io.Reader, Format) error
}

func TestHashFiles(t *testing.T) {
	for _, format := range []Format{Text, Binary} {
		for kind, h := range map[string]storedTable{"chained_hash": NewChainedHash(1), "cuckoo_hash": NewCuckooHash(1)} {
			var file bytes.Buffer
			h.Set("", -7)
			h.Set("два слова", 42)
			require.NoError(t, h.Save(&file, format))
			h.Set("лишний", 1)
			require.NoError(t, h.Load(&file, format))
			require.Equal(t, 2, h.Len())
			value, ok := h.Get("")
			require.True(t, ok)
			require.Equal(t, -7, value)
			value, ok = h.Get("два слова")
			require.True(t, ok)
			require.Equal(t, 42, value)

			data := snapshot{Kind: kind, Pairs: []pair{{"ключ", 1}, {"ключ", 2}}}
			require.NoError(t, writeSnapshot(&file, format, data))
			require.Error(t, h.Load(&file, format))
			require.Equal(t, 2, h.Len())
			require.Error(t, h.Load(strings.NewReader("обрыв"), format))
		}
	}
}

type brokenWriter struct{}

func (brokenWriter) Write([]byte) (int, error) {
	return 0, errors.New("ошибка записи")
}

func TestDamagedFile(t *testing.T) {
	var a Array
	a.PushBack("старое")
	for _, format := range []Format{Text, Binary} {
		require.Error(t, a.Save(brokenWriter{}, format))
		for _, data := range []snapshot{
			{Kind: "stack"}, {Kind: "array", Values: make([]string, 201)},
			{Kind: "array", Pairs: []pair{{"x", 1}}},
		} {
			var file bytes.Buffer
			require.NoError(t, writeSnapshot(&file, format, data))
			require.Error(t, a.Load(&file, format))
			require.Equal(t, []string{"старое"}, a.Values())
		}
		var file bytes.Buffer
		require.NoError(t, a.Save(&file, format))
		file.WriteString("лишнее")
		require.Error(t, a.Load(&file, format))
	}
	require.Error(t, a.Save(io.Discard, "bad"))
	require.Error(t, a.Load(strings.NewReader(""), "bad"))
	for _, bad := range []string{
		`{"type":"array","version":2}`,
		`{"type":"array","version":1,"extra":2}`,
	} {
		require.Error(t, a.Load(strings.NewReader(bad), Text))
	}
	var tree FullBinaryTree
	require.Error(t, tree.Load(strings.NewReader(`{"version":1,"type":"tree","values":["A"]}`), Text))
	var h CuckooHash
	require.Error(t, h.Load(strings.NewReader(`{"version":1,"type":"cuckoo_hash","root":{"value":"A"}}`), Text))
}
