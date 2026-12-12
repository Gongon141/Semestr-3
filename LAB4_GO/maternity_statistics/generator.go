package maternity

import "strconv"

// Сохраняет последовательность исходного std::mt19937 с зерном 42.
type mt19937 struct {
	state [624]uint32
	index int
}

func newGenerator(seed uint32) *mt19937 {
	g := &mt19937{index: 624}
	g.state[0] = seed
	for i := 1; i < len(g.state); i++ {
		previous := g.state[i-1]
		g.state[i] = 1812433253*(previous^(previous>>30)) + uint32(i)
	}
	return g
}

func (g *mt19937) next() uint32 {
	if g.index == len(g.state) {
		for i := range g.state {
			high := g.state[i] & 0x80000000
			low := g.state[(i+1)%len(g.state)] & 0x7fffffff
			combined := high | low
			value := g.state[(i+397)%len(g.state)] ^ (combined >> 1)
			if combined&1 != 0 {
				value ^= 0x9908b0df
			}
			g.state[i] = value
		}
		g.index = 0
	}

	value := g.state[g.index]
	g.index++
	value ^= value >> 11
	value ^= (value << 7) & 0x9d2c5680
	value ^= (value << 15) & 0xefc60000
	return value ^ (value >> 18)
}

// Равномерное целое из закрытого интервала, как в libstdc++.
func (g *mt19937) integer(first, last int) int {
	width := uint32(last - first + 1)
	threshold := -width % width
	for {
		product := uint64(g.next()) * uint64(width)
		if uint32(product) >= threshold {
			return first + int(product>>32)
		}
	}
}

func generateRecords(count int) []record {
	generator := newGenerator(42)
	records := make([]record, count)
	for i := range records {
		records[i] = record{
			name: "Women_" + strconv.Itoa(i),
			motherBirth: date{
				day:   generator.integer(1, 28),
				month: generator.integer(1, 12),
				year:  generator.integer(1950, 2005),
			},
			childBirth: date{
				day:   generator.integer(1, 28),
				month: generator.integer(1, 12),
				year:  generator.integer(2010, 2025),
			},
		}
	}
	return records
}
