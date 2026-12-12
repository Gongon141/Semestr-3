package synchronization

import "sync"

// Монитор объединяет мьютекс и условную переменную вокруг признака занятости.
type monitor struct {
	condition *sync.Cond
	held      bool
}

func newMonitor() *monitor {
	return &monitor{condition: sync.NewCond(&sync.Mutex{})}
}

func (m *monitor) Lock() {
	m.condition.L.Lock()
	for m.held {
		m.condition.Wait()
	}
	m.held = true
	m.condition.L.Unlock()
}

func (m *monitor) Unlock() {
	m.condition.L.Lock()
	m.held = false
	m.condition.Signal()
	m.condition.L.Unlock()
}
