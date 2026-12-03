package main

import (
	"bufio"
	"fmt"
	"io"
	"os"
	"syscall"
	"unsafe"

	"lab2/tasks"
)

func main() {
	if err := run(); err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка:", err)
		os.Exit(1)
	}
}

// TCGETS возвращает настройки терминала Linux. Для канала и файла запрос завершается ошибкой.
func isTerminal(file *os.File) bool {
	var settings syscall.Termios
	_, _, err := syscall.Syscall(syscall.SYS_IOCTL, file.Fd(), syscall.TCGETS, uintptr(unsafe.Pointer(&settings)))
	return err == 0
}

func run() error {
	if len(os.Args) != 2 {
		return fmt.Errorf("укажи режим: stack, set, sets, pyramid, tree, routes или cache")
	}

	input := bufio.NewReader(os.Stdin)
	output := os.Stdout
	switch os.Args[1] {
	case "stack":
		return tasks.RunPostfix(input, output)
	case "set":
		return tasks.RunSet(input, output)
	case "sets":
		return tasks.RunIntersection(input, output)
	case "pyramid":
		return tasks.RunPyramid(input, output)
	case "tree":
		return tasks.RunTree(input, output)
	case "routes":
		return tasks.RunRoutes(input, output)
	case "cache":
		var liveOutput io.Writer
		if isTerminal(os.Stdin) && isTerminal(os.Stderr) {
			liveOutput = os.Stderr
		}
		return tasks.RunCache(input, output, liveOutput)
	default:
		return fmt.Errorf("неизвестный режим %s", os.Args[1])
	}
}
