package tasks

import (
	"fmt"
	"io"
	"math"
	"strconv"

	"lab2/structures"
)

type server struct {
	name     string
	delays   *structures.ChainedHash[uint64] // Соседний сервер → задержка.
	distance uint64
	previous *server
	reached  bool
	visited  bool
}

// Таблица находит сервер по имени, список задаёт порядок обхода серверов.
type network struct {
	byName  *structures.ChainedHash[*server]
	servers structures.SinglyList[*server]
}

func (net *network) getOrCreate(name string) *server {
	if existing, found := net.byName.Get(name); found {
		return existing
	}
	added := &server{name: name, delays: structures.NewChainedHash[uint64](4)}
	net.byName.Set(name, added)
	net.servers.PushBack(added)
	return added
}

func (net *network) setRoute(from, to string, delay uint64) {
	source := net.getOrCreate(from)
	net.getOrCreate(to)
	source.delays.Set(to, delay)
}

func (net *network) closest() *server {
	var best *server
	for node := net.servers.First(); node != nil; node = node.Next {
		current := node.Value
		if !current.reached || current.visited {
			continue
		}
		if best == nil || current.distance < best.distance {
			best = current
		}
	}
	return best
}

func (net *network) resetSearch() {
	for node := net.servers.First(); node != nil; node = node.Next {
		current := node.Value
		current.distance = 0
		current.previous = nil
		current.reached = false
		current.visited = false
	}
}

// Шаг Дейкстры. Проверяем, улучшает ли переход через current путь к соседу.
func (net *network) updateNeighbors(current *server) {
	for node := net.servers.First(); node != nil; node = node.Next {
		next := node.Value
		delay, found := current.delays.Get(next.name)
		if !found || next.visited || delay > math.MaxUint64-current.distance {
			continue
		}
		candidate := current.distance + delay
		if !next.reached || candidate < next.distance {
			next.distance = candidate
			next.reached = true
			next.previous = current
		}
	}
}

func printPath(finish *server, output io.Writer) {
	// По ссылкам на предков путь идёт с конца. Стек разворачивает порядок.
	var path structures.Stack
	for current := finish; current != nil; current = current.previous {
		path.Push(current.name)
	}
	first, _ := path.Pop()
	fmt.Fprintf(output, "%d\n%s", finish.distance, first)
	for name, ok := path.Pop(); ok; name, ok = path.Pop() {
		fmt.Fprint(output, " -> ", name)
	}
	fmt.Fprintln(output)
}

func (net *network) shortestPath(from, to string, output io.Writer) {
	source, hasSource := net.byName.Get(from)
	finish, hasFinish := net.byName.Get(to)
	if !hasSource || !hasFinish {
		fmt.Fprintln(output, "Маршрут не найден")
		return
	}
	net.resetSearch()
	source.reached = true
	for {
		current := net.closest()
		if current == nil {
			fmt.Fprintln(output, "Маршрут не найден")
			return
		}
		if current == finish {
			printPath(finish, output)
			return
		}
		current.visited = true
		net.updateNeighbors(current)
	}
}

func RunRoutes(input io.Reader, output io.Writer) error {
	net := network{byName: structures.NewChainedHash[*server](8)}
	for {
		var command, from, to string
		if _, err := fmt.Fscan(input, &command); err == io.EOF {
			return nil
		} else if err != nil {
			return err
		}
		if _, err := fmt.Fscan(input, &from, &to); err != nil {
			return fmt.Errorf("ожидались два имени сервера")
		}
		switch command {
		case "SET":
			var token string
			if _, err := fmt.Fscan(input, &token); err != nil {
				return fmt.Errorf("укажи задержку маршрута")
			}
			delay, err := strconv.ParseUint(token, 10, 64)
			if err != nil {
				return fmt.Errorf("задержка должна быть целым неотрицательным числом")
			}
			net.setRoute(from, to, delay)
		case "GET":
			net.shortestPath(from, to, output)
		default:
			return fmt.Errorf("неизвестная команда %s", command)
		}
	}
}
