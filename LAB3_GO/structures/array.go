package structures

import (
	"errors"
	"io"
)

const maxArraySize = 200

// Array — статический массив на 200 строк.
type Array struct {
	data [maxArraySize]string
	size int
}

func (a *Array) PushBack(value string) bool {
	if a.size == maxArraySize {
		return false
	}
	a.data[a.size] = value
	a.size++
	return true
}

func (a *Array) Insert(index int, value string) bool {
	if index < 0 || index > a.size || a.size == maxArraySize {
		return false
	}

	// Сдвигаем элементы вправо и освобождаем нужную ячейку.
	for i := a.size; i > index; i-- {
		a.data[i] = a.data[i-1]
	}
	a.data[index] = value
	a.size++
	return true
}

func (a *Array) Remove(index int) bool {
	if index < 0 || index >= a.size {
		return false
	}

	// После удаления закрываем пустое место сдвигом влево.
	for i := index; i < a.size-1; i++ {
		a.data[i] = a.data[i+1]
	}
	a.size--
	a.data[a.size] = ""
	return true
}

func (a *Array) Set(index int, value string) bool {
	if index < 0 || index >= a.size {
		return false
	}
	a.data[index] = value
	return true
}

func (a *Array) Get(index int) (string, bool) {
	if index < 0 || index >= a.size {
		return "", false
	}
	return a.data[index], true
}

func (a *Array) Len() int {
	return a.size
}

func (a *Array) Values() []string {
	result := make([]string, a.size)
	copy(result, a.data[:a.size])
	return result
}

func (a *Array) Save(w io.Writer, format Format) error {
	data := snapshot{Kind: "array", Values: a.Values()}
	return writeSnapshot(w, format, data)
}

func (a *Array) Load(r io.Reader, format Format) error {
	data, err := readSnapshot(r, format, "array")
	if err != nil {
		return err
	}
	var restored Array
	for _, value := range data.Values {
		if !restored.PushBack(value) {
			return errors.New("в файле больше 200 элементов массива")
		}
	}
	*a = restored
	return nil
}
