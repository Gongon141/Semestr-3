package console

import (
	"bufio"
	"bytes"
	"fmt"
	"path/filepath"
	"strings"
	"testing"

	"github.com/stretchr/testify/require"
)

func runInput(t *testing.T, name, commands string) string {
	t.Helper()
	var output bytes.Buffer
	input := bufio.NewReader(strings.NewReader(commands))
	require.NoError(t, Run(name, input, &output))
	return output.String()
}

func TestArrayCommands(t *testing.T) {
	commands := "\nget 0\npush A\ninsert 0 B\nset 1 C\nget 0\nget 1\nsize\n"
	commands += "remove 0\nprint\nset 0abc D\nget\nsize extra\nprint extra\n"
	commands += "unknown\npush \"без кавычки\npush \"A\"B\npush \"два слова\"\nexit\nget 0"
	want := []string{"ERROR", "OK", "OK", "OK", "B", "C", "2", "OK", "[ C ]",
		"ERROR", "ERROR", "ERROR", "ERROR", "ERROR", "ERROR", "ERROR", "OK"}
	require.Equal(t, strings.Join(want, "\n")+"\n", runInput(t, "array", commands))
}

func TestListCommands(t *testing.T) {
	commands := "pushfront B\npushback D\nbefore B A\nafter B C\nprint\nreverse\n"
	commands += "removeafter B\nremovebefore B\nget 0\ncontains D\ncontains X\nremove D\n"
	commands += "pushback E\npopfront\npopback\nget 0\nget bad\nunknown\nunknown K\n"
	commands += "unknown K V\nunknown K V more\nexit"
	want := []string{
		"OK", "OK", "OK", "OK", "[ A B C D ]", "[ D C B A ]",
		"OK", "OK", "B", "YES", "NO", "OK", "OK", "OK", "OK",
		"ERROR", "ERROR", "ERROR", "ERROR", "ERROR", "ERROR",
	}
	for _, name := range []string{"slist", "dlist"} {
		t.Run(name, func(t *testing.T) {
			require.Equal(t, strings.Join(want, "\n")+"\n", runInput(t, name, commands))
		})
	}
}

func TestQueueAndStackCommands(t *testing.T) {
	commands := "push A\npush B\nprint\npeek\npop\npop\npop\npop extra\nunknown\nexit"
	require.Equal(t, "OK\nOK\nНачало -> A B <- конец\nA\nA\nB\nERROR\nERROR\nERROR\n",
		runInput(t, "queue", commands))
	require.Equal(t, "OK\nOK\nВершина -> B A \nB\nB\nA\nERROR\nERROR\nERROR\n",
		runInput(t, "stack", commands))
}

func TestTreeAndHashCommands(t *testing.T) {
	commands := "print\ninsert A\nchildren A B C\nfull\nprint\n"
	commands += "remove B\ncontains B\ncontains C\nprint extra\nunknown\nunknown A\n"
	want := "Дерево пусто\nOK\nOK\nYES\n    C\nA\n    B\nOK\nNO\nYES\nERROR\nERROR\nERROR\n"
	require.Equal(t, want, runInput(t, "tree", commands))

	for _, name := range []string{"chains", "cuckoo"} {
		hashCommands := "set A 10\nset A -5\nget A\nsize\nremove A\nget A\n"
		hashCommands += "set B x\nget B extra\nget\nset B\nsize extra\nunknown B"
		require.Equal(t, "OK\nOK\n-5\n1\nOK\nNOT FOUND\nERROR\nERROR\nERROR\nERROR\nERROR\nERROR\n",
			runInput(t, name, hashCommands))
	}
}

func TestSaveAndLoadCommands(t *testing.T) {
	dir := t.TempDir()
	for _, format := range []string{"text", "binary"} {
		path := filepath.Join(dir, "стек тест."+format)
		command := fmt.Sprintf("push низ\npush верх\nsave %s %q\n", format, path)
		require.Equal(t, "OK\nOK\nOK\n", runInput(t, "stack", command))
		command = fmt.Sprintf("load %s %q\npeek\npop\npop\n", format, path)
		require.Equal(t, "OK\nверх\nверх\nниз\n", runInput(t, "stack", command))
	}

	require.Contains(t, runInput(t, "stack", "help"), "save text|binary")
	require.Equal(t, "OK\nERROR\nERROR\nERROR\nERROR\nA\n",
		runInput(t, "stack", fmt.Sprintf("push A\nload text %q\nsave binary %q\nsave bad file\nload binary \"\"\npeek",
			filepath.Join(dir, "missing"), dir)))
}
