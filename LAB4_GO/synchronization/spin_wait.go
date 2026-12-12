package synchronization

import (
	"runtime"
	"sync/atomic"
	"time"
)

type spinWaitLock struct {
	held atomic.Bool
}

func (s *spinWaitLock) Lock() {
	const busySpins = 10
	const yieldSpins = 20

	for attempt := 0; s.held.Swap(true); attempt++ {
		switch {
		case attempt < busySpins:
			// Первые попытки выполняются без ожидания.
		case attempt < busySpins+yieldSpins:
			runtime.Gosched()
		default:
			time.Sleep(time.Microsecond)
		}
	}
}

func (s *spinWaitLock) Unlock() {
	s.held.Store(false)
}
