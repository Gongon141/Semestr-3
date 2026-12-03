package tasks

import (
	"bufio"
	"fmt"
	"io"
	"strings"

	"lab2/structures"
)

func RunSet(input *bufio.Reader, output io.Writer) error {
	defaultSet := structures.NewSet()
	namedSets := structures.NewChainedHash[*structures.Set](8)
	for {
		line, readErr := input.ReadString('\n')
		if readErr != nil && readErr != io.EOF {
			return readErr
		}
		words := strings.Fields(line)
		if len(words) > 0 {
			answer, err := applySetCommand(defaultSet, namedSets, words)
			if err != nil {
				return err
			}
			if _, err := fmt.Fprintln(output, answer); err != nil {
				return err
			}
		}
		if readErr == io.EOF {
			return nil
		}
	}
}

func applySetCommand(defaultSet *structures.Set, namedSets *structures.ChainedHash[*structures.Set], words []string) (string, error) {
	if len(words) < 2 {
		return "", fmt.Errorf("укажи значение после команды %s", words[0])
	}
	if len(words) > 3 {
		return "", fmt.Errorf("лишние аргументы в запросе")
	}

	// SETADD 3 работает с общим множеством, SETADD A 3 — с множеством A.
	selected := defaultSet
	value := words[1]
	if len(words) == 3 {
		name := words[1]
		value = words[2]
		selected, _ = namedSets.Get(name)
		if selected == nil && words[0] == "SETADD" {
			selected = structures.NewSet()
			namedSets.Set(name, selected)
		}
	}
	switch words[0] {
	case "SETADD":
		selected.Add(value)
		return "OK", nil
	case "SETDEL":
		if selected != nil && selected.Remove(value) {
			return "OK", nil
		}
		return "FALSE", nil
	case "SET_AT":
		if selected != nil && selected.Contains(value) {
			return "TRUE", nil
		}
		return "FALSE", nil
	default:
		return "", fmt.Errorf("неизвестная команда множества %s", words[0])
	}
}
