package common

import "time"

// Stopwatch измеряет длительность с помощью монотонных часов Go.
type Stopwatch struct {
	started time.Time
	elapsed time.Duration
	running bool
}

func (s *Stopwatch) Start() {
	s.started = time.Now()
	s.running = true
}

func (s *Stopwatch) Stop() {
	if s.running {
		s.elapsed += time.Since(s.started)
		s.running = false
	}
}

func (s *Stopwatch) Reset() {
	*s = Stopwatch{}
}

func (s *Stopwatch) Restart() {
	s.Reset()
	s.Start()
}

func (s *Stopwatch) ElapsedMilliseconds() float64 {
	elapsed := s.elapsed
	if s.running {
		elapsed += time.Since(s.started)
	}
	return float64(elapsed) / float64(time.Millisecond)
}
