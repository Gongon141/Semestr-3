package structures

// Хешируем строку по байтам. Seed задаёт начальное состояние вычисления.
func hashKey(key string, seed uint64) uint64 {
	hash := uint64(14695981039346656037) ^ seed
	for i := 0; i < len(key); i++ {
		hash ^= uint64(key[i])
		hash *= 1099511628211
	}
	hash ^= hash >> 33
	hash *= 0xff51afd7ed558ccd
	hash ^= hash >> 33
	hash *= 0xc4ceb9fe1a85ec53
	return hash ^ (hash >> 33)
}
