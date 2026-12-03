package structures

const MaxBlocks = 100000

type Block struct {
	Width  int64
	Height int64
}

// Массив заранее выделяет ячейки для блоков. size хранит число занятых.
type Array struct {
	data [MaxBlocks]Block
	size int
}

func (array *Array) PushBack(block Block) bool {
	if array.size == MaxBlocks {
		return false
	}
	array.data[array.size] = block
	array.size++
	return true
}

func (array *Array) Get(index int) Block {
	return array.data[index]
}

func (array *Array) Len() int {
	return array.size
}

func (array *Array) SortByWidth() {
	// Сначала строим кучу. Самый широкий блок окажется в нулевой ячейке.
	for root := array.size/2 - 1; root >= 0; root-- {
		array.siftDown(root, array.size)
	}
	for end := array.size - 1; end > 0; end-- {
		array.data[0], array.data[end] = array.data[end], array.data[0]
		array.siftDown(0, end)
	}
}

func (array *Array) siftDown(root, end int) {
	for root*2+1 < end {
		child := root*2 + 1
		if child+1 < end && array.data[child+1].Width > array.data[child].Width {
			child++
		}
		if array.data[root].Width >= array.data[child].Width {
			return
		}
		array.data[root], array.data[child] = array.data[child], array.data[root]
		root = child
	}
}
