package banker

import (
	"fmt"
	"io"
	"strings"
)

type scheduler struct {
	allocation [][]int64
	need       [][]int64
	available  []int64
}

func fits(required, available []int64) bool {
	for i, amount := range required {
		if amount > available[i] {
			return false
		}
	}
	return true
}

func (s *scheduler) safeSequence() ([]int, bool) {
	work := append([]int64(nil), s.available...)
	finished := make([]bool, len(s.allocation))
	order := make([]int, 0, len(finished))

	for len(order) < len(finished) {
		before := len(order)
		for pid, need := range s.need {
			if finished[pid] || !fits(need, work) {
				continue
			}
			// Моделируем завершение процесса и возврат уже выданных ресурсов.
			for j, allocation := range s.allocation[pid] {
				work[j] += allocation
			}
			finished[pid] = true
			order = append(order, pid)
		}
		if len(order) == before {
			return order, false
		}
	}
	return order, true
}

func (s *scheduler) applyRequest(pid int, request []int64, direction int64) {
	for resource, amount := range request {
		amount *= direction
		s.available[resource] -= amount
		s.allocation[pid][resource] += amount
		s.need[pid][resource] -= amount
	}
}

func (s *scheduler) requestResources(output io.Writer, pid int, request []int64) {
	if !fits(request, s.need[pid]) {
		fmt.Fprintln(output, "Ошибка: запрос > Need")
		return
	}
	if !fits(request, s.available) {
		fmt.Fprintf(output, "P%d ждёт ресурсов\n", pid)
		return
	}

	s.applyRequest(pid, request, 1)
	if _, safe := s.safeSequence(); safe {
		fmt.Fprintf(output, "Запрос P%d удовлетворён.\n", pid)
		return
	}
	s.applyRequest(pid, request, -1)
	fmt.Fprintf(output, "Запрос P%d отклонён (небезопасно).\n", pid)
}

func (s *scheduler) printStatus(output io.Writer) {
	order, safe := s.safeSequence()
	if !safe {
		fmt.Fprintln(output, "Система НЕБЕЗОПАСНА (возможен deadlock).")
		return
	}
	names := make([]string, len(order))
	for i, process := range order {
		names[i] = fmt.Sprintf("P%d", process)
	}
	fmt.Fprintln(output, "Система БЕЗОПАСНА. Последовательность:", strings.Join(names, " -> "))
}
