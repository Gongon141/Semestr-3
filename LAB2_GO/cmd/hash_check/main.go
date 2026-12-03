package main

import (
	"fmt"
	"io"
	"math/rand"
	"os"
	"strconv"
	"time"

	"lab2/structures"
)

const keyCount = 3000

type measuredHash interface {
	Set(string, int)
	Get(string) (int, bool)
	Remove(string) bool
	Checks() int
	ResetChecks()
}

func main() {
	if err := runHashComparison(os.Stdout); err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка:", err)
		os.Exit(1)
	}
}

func runHashComparison(output io.Writer) error {
	const totalSlots = 8192
	random := rand.New(rand.NewSource(42))
	var keys, missing [keyCount]string
	// Для обеих таблиц используем одни и те же ключи и запросы.
	for i := range keys {
		index := strconv.Itoa(i)
		keys[i] = strconv.FormatUint(uint64(random.Uint32()), 10) + ":" + index
		missing[i] = "нет:" + index
	}

	chains := structures.NewChainedHash[int](totalSlots)
	cuckoo := structures.NewCuckooHash(totalSlots / 2)
	fmt.Fprintf(output, "Начальных ячеек: %d, ключей: %d. Поисков: %d (половина успешных).\n", totalSlots, keyCount, 2*keyCount)
	if err := measureHash(output, "Цепочки", chains, &keys, &missing); err != nil {
		return err
	}
	if err := measureHash(output, "Кукушка", cuckoo, &keys, &missing); err != nil {
		return err
	}
	_, err := fmt.Fprintf(output, "Перестроений у кукушки: %d\n", cuckoo.Rebuilds())
	return err
}

func measureHash(output io.Writer, name string, table measuredHash, keys, missing *[keyCount]string) error {
	start := time.Now()
	for index, key := range keys {
		table.Set(key, index)
	}
	insertTime := time.Since(start)

	table.ResetChecks()
	start = time.Now()
	for index, key := range keys {
		value, found := table.Get(key)
		_, foundMissing := table.Get(missing[index])
		if !found || value != index || foundMissing {
			return fmt.Errorf("хеш-таблица вернула неверный результат")
		}
	}
	searchTime := time.Since(start)
	comparisons := float64(table.Checks()) / (2 * keyCount)
	fmt.Fprintf(output, "%s: вставка %.3f мкс, поиск %.3f мкс, сравнений ключей на запрос %.3f\n",
		name, float64(insertTime)/float64(time.Microsecond), float64(searchTime)/float64(time.Microsecond), comparisons)

	// Проверяем замену значения и удаление отдельно от замера.
	key := keys[0]
	table.Set(key, -1)
	if value, found := table.Get(key); !found || value != -1 {
		return fmt.Errorf("ошибка обновления в хеш-таблице")
	}
	if !table.Remove(key) {
		return fmt.Errorf("ошибка обновления или удаления в хеш-таблице")
	}
	if _, found := table.Get(key); found {
		return fmt.Errorf("ошибка обновления или удаления в хеш-таблице")
	}
	return nil
}
