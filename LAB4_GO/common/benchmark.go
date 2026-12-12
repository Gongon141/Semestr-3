package common

import (
	"fmt"
	"io"
	"math"
	"sort"
)

// BenchmarkStats хранит результаты измерений в миллисекундах.
type BenchmarkStats struct {
	Min, Max, Mean, Median, StdDev float64
	Runs                           int
}

func Measure(operation func(), warmups, runs int) BenchmarkStats {
	for i := 0; i < warmups; i++ {
		operation()
	}

	times := make([]float64, runs)
	var stopwatch Stopwatch
	var sum float64
	for i := range times {
		stopwatch.Restart()
		operation()
		stopwatch.Stop()
		times[i] = stopwatch.ElapsedMilliseconds()
		sum += times[i]
	}

	sort.Float64s(times)
	mean := sum / float64(runs)
	var squaredDifference float64
	for _, sample := range times {
		difference := sample - mean
		squaredDifference += difference * difference
	}
	return BenchmarkStats{
		Min:    times[0],
		Max:    times[runs-1],
		Mean:   mean,
		Median: times[runs/2],
		StdDev: math.Sqrt(squaredDifference / float64(runs)),
		Runs:   runs,
	}
}

func PrintBenchmarkHeader(output io.Writer, title string) {
	fmt.Fprintf(output, "\n=== Benchmark: %s ===\n", title)
	fmt.Fprintf(output, "%-24s %-12s %-12s %-12s %s\n",
		"Case", "Min(ms)", "Mean(ms)", "Median(ms)", "StdDev")
}

func PrintBenchmarkRow(output io.Writer, title string, stats BenchmarkStats) {
	fmt.Fprintf(output, "%-24s %-12.3f %-12.3f %-12.3f %.3f\n",
		title, stats.Min, stats.Mean, stats.Median, stats.StdDev)
}
