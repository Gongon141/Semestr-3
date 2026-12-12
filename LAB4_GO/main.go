package main

import (
	"bufio"
	"fmt"
	"os"

	banker "lab4/bankers_algorithm"
	maternity "lab4/maternity_statistics"
	"lab4/synchronization"
)

func main() {
	input := bufio.NewReader(os.Stdin)
	output := os.Stdout

	for {
		fmt.Fprint(output, "\n=== Лабораторная работа №4. Многопоточность ===\n"+
			"  1. Примитивы синхронизации\n"+
			"  2. Роддом (вариант 16)\n"+
			"  3. Алгоритм банкира (вариант 1)\n"+
			"  0. Выход\n"+
			"Выбор: ")

		var choice int
		if _, err := fmt.Fscan(input, &choice); err != nil {
			return
		}

		switch choice {
		case 1:
			synchronization.Run(input, output)
		case 2:
			maternity.Run(input, output)
		case 3:
			banker.Run(input, output)
		case 0:
			return
		default:
			fmt.Fprintln(output, "Неверный пункт.")
		}
	}
}
