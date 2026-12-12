package banker

import (
	"fmt"
	"io"
	"math"
)

func readResources(input io.Reader, count int) ([]int64, error) {
	row := make([]int64, count)
	for i := range row {
		if _, err := fmt.Fscan(input, &row[i]); err != nil {
			return nil, fmt.Errorf("ожидалось %d неотрицательных целых чисел", count)
		}
	}
	for _, amount := range row {
		if amount < 0 {
			return nil, fmt.Errorf("количество ресурсов должно быть неотрицательным")
		}
	}
	return row, nil
}

func readMatrix(input io.Reader, rows, columns int) ([][]int64, error) {
	matrix := make([][]int64, rows)
	for i := range matrix {
		row, err := readResources(input, columns)
		if err != nil {
			return nil, fmt.Errorf("строка %d: %w", i+1, err)
		}
		matrix[i] = row
	}
	return matrix, nil
}

func readScheduler(input io.Reader, output io.Writer) (*scheduler, error) {
	var processes, resources int
	fmt.Fprint(output, "Количество процессов: ")
	_, processError := fmt.Fscan(input, &processes)
	fmt.Fprint(output, "Количество типов ресурсов: ")
	_, resourceError := fmt.Fscan(input, &resources)
	if processError != nil || resourceError != nil || processes <= 0 || resources <= 0 {
		return nil, fmt.Errorf("размеры матриц должны быть целыми числами больше нуля")
	}

	fmt.Fprintf(output, "Матрица Allocation (%d x %d):\n", processes, resources)
	allocation, err := readMatrix(input, processes, resources)
	if err != nil {
		return nil, fmt.Errorf("Allocation: %w", err)
	}
	fmt.Fprintln(output, "Матрица Max:")
	maximum, err := readMatrix(input, processes, resources)
	if err != nil {
		return nil, fmt.Errorf("Max: %w", err)
	}
	fmt.Fprintf(output, "Вектор Available (%d): ", resources)
	available, err := readResources(input, resources)
	if err != nil {
		return nil, fmt.Errorf("Available: %w", err)
	}

	total := append([]int64(nil), available...)
	// После проверки превращаем Max в матрицу Need на месте.
	for i, row := range allocation {
		for j, amount := range row {
			if amount > maximum[i][j] {
				return nil, fmt.Errorf("в строке P%d Allocation превышает Max", i)
			}
			if amount > math.MaxInt64-total[j] {
				return nil, fmt.Errorf("суммарное количество ресурсов слишком велико")
			}
			total[j] += amount
			maximum[i][j] -= amount
		}
	}
	return &scheduler{allocation: allocation, need: maximum, available: available}, nil
}

func Run(input io.Reader, output io.Writer) {
	fmt.Fprintln(output, "\n--- Задание 3: алгоритм банкира (вариант 1) ---")
	s, err := readScheduler(input, output)
	if err != nil {
		fmt.Fprintln(output, "Ошибка:", err)
		return
	}
	s.printStatus(output)

	var pid int
	fmt.Fprint(output, "\nНомер процесса для запроса (-1 — выход): ")
	if _, err := fmt.Fscan(input, &pid); err != nil || pid < 0 {
		return
	}
	if pid >= len(s.allocation) {
		fmt.Fprintln(output, "Ошибка: неверный номер процесса.")
		return
	}
	fmt.Fprintf(output, "Введите %d чисел: ", len(s.available))
	request, err := readResources(input, len(s.available))
	if err != nil {
		fmt.Fprintln(output, "Ошибка:", err)
		return
	}
	s.requestResources(output, pid, request)
	s.printStatus(output)
}
