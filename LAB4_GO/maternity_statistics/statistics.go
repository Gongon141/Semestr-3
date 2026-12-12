package maternity

import (
	"fmt"
	"io"
	"sync"

	"lab4/common"
)

type date struct {
	day, month, year int
}

func (d date) key() int {
	return d.year*10000 + d.month*100 + d.day
}

type record struct {
	name                    string
	motherBirth, childBirth date
}

func (r record) motherAgeAtBirth() int {
	age := r.childBirth.year - r.motherBirth.year
	if r.childBirth.month < r.motherBirth.month ||
		(r.childBirth.month == r.motherBirth.month && r.childBirth.day < r.motherBirth.day) {
		age--
	}
	return age
}

type totals struct {
	ageSum int64
	found  int
}

func (t totals) averageAge() float64 {
	if t.found == 0 {
		return 0
	}
	return float64(t.ageSum) / float64(t.found)
}

func processSingle(data []record, first, last int) totals {
	var result totals
	for _, entry := range data {
		birth := entry.childBirth.key()
		if birth >= first && birth <= last {
			result.ageSum += int64(entry.motherAgeAtBirth())
			result.found++
		}
	}
	return result
}

func processMulti(data []record, first, last, workers int) totals {
	partial := make([]totals, workers)
	blockSize := len(data) / workers
	remaining := len(data) % workers
	var finished sync.WaitGroup
	finished.Add(workers)

	begin := 0
	for i := range partial {
		end := begin + blockSize
		if i < remaining {
			end++
		}
		go func(index int, block []record) {
			defer finished.Done()
			partial[index] = processSingle(block, first, last)
		}(i, data[begin:end])
		begin = end
	}
	finished.Wait()

	var result totals
	for _, local := range partial {
		result.ageSum += local.ageSum
		result.found += local.found
	}
	return result
}

func Run(input io.Reader, output io.Writer) {
	fmt.Fprintln(output, "\n--- Задание 2: роддом (вариант 16) ---")
	var count, workers int
	fmt.Fprint(output, "Введите размер массива данных (количество записей): ")
	_, countError := fmt.Fscan(input, &count)
	fmt.Fprint(output, "Введите количество потоков для многопоточной версии: ")
	_, workersError := fmt.Fscan(input, &workers)
	if countError != nil || workersError != nil || count <= 0 || workers <= 0 {
		fmt.Fprintln(output, "Ошибка: значения должны быть целыми числами больше нуля.")
		return
	}

	first := date{day: 1, month: 1, year: 2020}.key()
	last := date{day: 31, month: 12, year: 2022}.key()
	fmt.Fprintf(output, "\nГенерация %d записей...\n", count)
	data := generateRecords(count)

	var stopwatch common.Stopwatch
	stopwatch.Start()
	sequential := processSingle(data, first, last)
	stopwatch.Stop()
	sequentialTime := stopwatch.ElapsedMilliseconds()

	stopwatch.Restart()
	parallel := processMulti(data, first, last, workers)
	stopwatch.Stop()
	parallelTime := stopwatch.ElapsedMilliseconds()

	speedup := 0.0
	if parallelTime > 0 {
		speedup = sequentialTime / parallelTime
	}

	fmt.Fprintf(output, "\nРезультаты (Записей: %d, Потоков: %d):\n", count, workers)
	fmt.Fprintf(output, "Однопоточно : avg = %.2f лет, найдено = %d, время = %.2f мс\n",
		sequential.averageAge(), sequential.found, sequentialTime)
	fmt.Fprintf(output, "Многопоточно: avg = %.2f лет, найдено = %d, время = %.2f мс\n",
		parallel.averageAge(), parallel.found, parallelTime)
	fmt.Fprintf(output, "Ускорение   : %.2fx\n", speedup)
}
