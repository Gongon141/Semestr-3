package synchronization

import (
	"fmt"
	"io"
	"math"
	"sync"

	"lab4/common"
)

type benchmarkCase struct {
	name          string
	increment     counterOperation
	startTogether bool
}

func benchmarkCases() []benchmarkCase {
	semaphore := make(binarySemaphore, 1)
	semaphore.Unlock()

	return []benchmarkCase{
		{name: "Без синхронизации", increment: incrementWithoutLock},
		{name: "Mutex", increment: incrementWithLock(&sync.Mutex{})},
		{name: "Semaphore", increment: incrementWithLock(semaphore)},
		{name: "Barrier+Mutex", increment: incrementWithLock(&sync.Mutex{}), startTogether: true},
		{name: "SpinLock", increment: incrementWithLock(&spinLock{})},
		{name: "SpinWait", increment: incrementWithLock(&spinWaitLock{})},
		{name: "Monitor", increment: incrementWithLock(newMonitor())},
	}
}

func runWorkers(test benchmarkCase, workers, iterations int) int64 {
	var counter int64
	var finished sync.WaitGroup
	var barrier sync.WaitGroup
	finished.Add(workers)
	if test.startTogether {
		barrier.Add(workers)
	}

	for i := 0; i < workers; i++ {
		go func() {
			defer finished.Done()
			if test.startTogether {
				barrier.Done()
				barrier.Wait()
			}
			test.increment(&counter, iterations)
		}()
	}
	finished.Wait()
	return counter
}

func Run(input io.Reader, output io.Writer) {
	fmt.Fprintln(output, "\n--- Задание 1: гонка и примитивы синхронизации ---")
	var workers, iterations, runs int
	fmt.Fprint(output, "Введите количество потоков: ")
	_, workersError := fmt.Fscan(input, &workers)
	fmt.Fprint(output, "Введите количество итераций на поток: ")
	_, iterationsError := fmt.Fscan(input, &iterations)
	fmt.Fprint(output, "Введите количество замеров для статистики: ")
	_, runsError := fmt.Fscan(input, &runs)
	if workersError != nil || iterationsError != nil || runsError != nil ||
		workers <= 0 || iterations <= 0 || runs <= 0 {
		fmt.Fprintln(output, "Ошибка: значения должны быть целыми числами больше нуля.")
		return
	}
	if int64(workers) > math.MaxInt64/int64(iterations) {
		fmt.Fprintln(output, "Ошибка: итоговое значение счётчика слишком велико.")
		return
	}

	fmt.Fprintf(output, "\nЗапуск теста (Потоков: %d, Итераций: %d, Замеров: %d)...\n",
		workers, iterations, runs)
	common.PrintBenchmarkHeader(output, "Примитивы синхронизации")
	cases := benchmarkCases()
	for _, test := range cases {
		stats := common.Measure(func() { runWorkers(test, workers, iterations) }, 1, runs)
		common.PrintBenchmarkRow(output, test.name, stats)
	}

	fmt.Fprintf(output, "\nПроверка корректности (ожидаемое counter = %d):\n",
		int64(workers)*int64(iterations))
	for _, test := range cases {
		fmt.Fprintf(output, "  %-22s counter = %d\n",
			test.name, runWorkers(test, workers, iterations))
	}
}
