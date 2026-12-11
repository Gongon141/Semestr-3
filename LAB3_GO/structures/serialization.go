package structures

import (
	"encoding/gob"
	"encoding/json"
	"errors"
	"fmt"
	"io"
)

// Format задаёт представление файла. В обоих форматах хранятся тип и версия.
type Format string

const (
	Text   Format = "json"
	Binary Format = "gob"
)

type treeRecord struct {
	Value string      `json:"value"`
	Left  *treeRecord `json:"left,omitempty"`
	Right *treeRecord `json:"right,omitempty"`
}

type pair struct {
	Key   string `json:"key"`
	Value int    `json:"value"`
}

type snapshot struct {
	Version int         `json:"version"`
	Kind    string      `json:"type"`
	Values  []string    `json:"values,omitempty"`
	Root    *treeRecord `json:"root,omitempty"`
	Pairs   []pair      `json:"pairs,omitempty"`
}

func writeSnapshot(w io.Writer, format Format, data snapshot) error {
	data.Version = 1
	switch format {
	case Text:
		encoder := json.NewEncoder(w)
		encoder.SetIndent("", "  ")
		return encoder.Encode(data)
	case Binary:
		return gob.NewEncoder(w).Encode(data)
	default:
		return errors.New("неизвестный формат")
	}
}

func readSnapshot(r io.Reader, format Format, kind string) (snapshot, error) {
	var data snapshot
	var err error
	switch format {
	case Text:
		decoder := json.NewDecoder(r)
		decoder.DisallowUnknownFields()
		err = decoder.Decode(&data)
		if err == nil && decoder.Decode(&struct{}{}) != io.EOF {
			err = errors.New("после записи обнаружены лишние данные")
		}
	case Binary:
		decoder := gob.NewDecoder(r)
		err = decoder.Decode(&data)
		if err == nil && decoder.Decode(&struct{}{}) != io.EOF {
			err = errors.New("после записи обнаружены лишние данные")
		}
	default:
		err = errors.New("неизвестный формат")
	}
	if err != nil {
		return snapshot{}, err
	}
	if data.Kind != kind || data.Version != 1 {
		return snapshot{}, fmt.Errorf("ожидалась структура %s версии 1", kind)
	}
	switch kind {
	case "tree":
		if len(data.Values) != 0 || len(data.Pairs) != 0 {
			return snapshot{}, errors.New("в записи дерева есть посторонние элементы")
		}
	case "chained_hash", "cuckoo_hash":
		if len(data.Values) != 0 || data.Root != nil {
			return snapshot{}, errors.New("в записи таблицы есть посторонние элементы")
		}
	default:
		if data.Root != nil || len(data.Pairs) != 0 {
			return snapshot{}, errors.New("в записи последовательности есть посторонние элементы")
		}
	}
	return data, nil
}
