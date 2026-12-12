package synchronization

import (
	"runtime"
	"sync"
	"sync/atomic"
)

type counterOperation func(counter *int64, iterations int)

// Две отдельные атомарные операции моделируют потерю обновлений.
// Промежуток между чтением и записью позволяет горутинам прочитать одно значение.
func incrementWithoutLock(counter *int64, iterations int) {
	for i := 0; i < iterations; i++ {
		value := atomic.LoadInt64(counter)
		runtime.Gosched()
		atomic.StoreInt64(counter, value+1)
	}
}

func incrementWithLock(lock sync.Locker) counterOperation {
	return func(counter *int64, iterations int) {
		for i := 0; i < iterations; i++ {
			lock.Lock()
			(*counter)++
			lock.Unlock()
		}
	}
}

// Одноместный канал хранит разрешение двоичного семафора.
type binarySemaphore chan struct{}

func (s binarySemaphore) Lock() {
	<-s
}

func (s binarySemaphore) Unlock() {
	s <- struct{}{}
}

type spinLock struct {
	held atomic.Bool
}

func (s *spinLock) Lock() {
	for s.held.Swap(true) {
		// Активно ждём освобождения флага.
	}
}

func (s *spinLock) Unlock() {
	s.held.Store(false)
}
