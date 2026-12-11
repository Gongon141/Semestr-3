package main

import (
	"bytes"
	"os"
	"path/filepath"
	"strings"
	"testing"

	"github.com/stretchr/testify/require"
)

func TestDemo(t *testing.T) {
	var output bytes.Buffer
	runWithArgs := func(args ...string) error {
		return run(args, strings.NewReader(""), &output)
	}
	require.NoError(t, runWithArgs("--demo"))
	require.Contains(t, output.String(), "stack.json")
	dir := t.TempDir()
	require.NoError(t, runWithArgs(dir))

	files, err := os.ReadDir(dir)
	require.NoError(t, err)
	require.Len(t, files, 16)
	raw, err := os.ReadFile(filepath.Join(dir, "stack.json"))
	require.NoError(t, err)
	require.Contains(t, string(raw), "верх")
	require.Error(t, runWithArgs("a", "b"))
	require.Error(t, runWithArgs(filepath.Join(dir, "stack.json")))
	require.Error(t, roundTrip(examples()[0], filepath.Join(dir, "missing"), "json"))
	require.Error(t, roundTrip(examples()[0], dir, "bad format"))
}

func TestMenu(t *testing.T) {
	var output bytes.Buffer
	input := "9\n5\npush A\npush B\npop\nexit\n"
	require.NoError(t, run(nil, strings.NewReader(input), &output))
	require.Contains(t, output.String(), "5. Стек")
	require.Contains(t, output.String(), "Введи число от 0 до 8.")
	require.Contains(t, output.String(), "OK\nOK\nB\n")
	for _, input := range []string{"0", ""} {
		require.NoError(t, run(nil, strings.NewReader(input), &output))
	}
	require.NoError(t, run([]string{"--help"}, strings.NewReader(""), &output))
	require.Contains(t, output.String(), "--interactive")
	require.Error(t, run([]string{"--interactive"}, strings.NewReader(""), &output))
	require.Error(t, run([]string{"--interactive", "unknown"}, strings.NewReader(""), &output))
	output.Reset()
	require.NoError(t, run([]string{"--interactive", "queue"}, strings.NewReader("push A\npop"), &output))
	require.Equal(t, "OK\nA\n", output.String())
}
