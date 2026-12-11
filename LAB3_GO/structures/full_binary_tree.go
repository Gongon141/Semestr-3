package structures

import (
	"fmt"
	"io"
	"strings"
)

// IsFull проверяет, что у каждого узла либо два ребёнка, либо ни одного.
type treeNode struct {
	value string
	left  *treeNode
	right *treeNode
}

type FullBinaryTree struct {
	root *treeNode
}

// Поиск выполняется прямым обходом: корень, левая ветвь, правая ветвь.
func findTreeNode(node *treeNode, value string) *treeNode {
	if node == nil || node.value == value {
		return node
	}
	if found := findTreeNode(node.left, value); found != nil {
		return found
	}
	return findTreeNode(node.right, value)
}

func treeHeight(node *treeNode) int {
	if node == nil {
		return 0
	}
	leftHeight := treeHeight(node.left)
	rightHeight := treeHeight(node.right)
	if leftHeight > rightHeight {
		return leftHeight + 1
	}
	return rightHeight + 1
}

func insertTreeAtLevel(node *treeNode, level int, value string) bool {
	if node == nil {
		return false
	}
	if level == 1 {
		if node.left == nil {
			node.left = &treeNode{value: value}
			return true
		}
		if node.right == nil {
			node.right = &treeNode{value: value}
			return true
		}
		return false
	}

	if insertTreeAtLevel(node.left, level-1, value) {
		return true
	}
	return insertTreeAtLevel(node.right, level-1, value)
}

func (t *FullBinaryTree) Insert(value string) {
	if t.root == nil {
		t.root = &treeNode{value: value}
		return
	}

	// Ищем первое свободное место по уровням слева направо.
	height := treeHeight(t.root)
	for level := 1; level <= height; level++ {
		if insertTreeAtLevel(t.root, level, value) {
			return
		}
	}
}

func (t *FullBinaryTree) AddChildren(parent, leftValue, rightValue string) bool {
	node := findTreeNode(t.root, parent)
	// Пару детей можно добавить только существующему листу.
	if node == nil || node.left != nil || node.right != nil {
		return false
	}
	node.left = &treeNode{value: leftValue}
	node.right = &treeNode{value: rightValue}
	return true
}

// link указывает на поле родителя, которое нужно обнулить при удалении листа.
func removeLastLeaf(link **treeNode, level int, target *treeNode) bool {
	node := *link
	if node == nil {
		return false
	}
	if level == 1 {
		target.value = node.value
		*link = nil
		return true
	}

	// На заданной глубине ищем первый лист справа.
	if removeLastLeaf(&node.right, level-1, target) {
		return true
	}
	return removeLastLeaf(&node.left, level-1, target)
}

func (t *FullBinaryTree) Remove(value string) bool {
	target := findTreeNode(t.root, value)
	if target == nil {
		return false
	}
	return removeLastLeaf(&t.root, treeHeight(t.root), target)
}

func (t *FullBinaryTree) Contains(value string) bool {
	return findTreeNode(t.root, value) != nil
}

func isFullTree(node *treeNode) bool {
	// Пустая ветвь и лист удовлетворяют условию Full.
	if node == nil || node.left == nil && node.right == nil {
		return true
	}
	// Ровно один ребёнок нарушает условие Full.
	if node.left == nil || node.right == nil {
		return false
	}
	return isFullTree(node.left) && isFullTree(node.right)
}

func (t *FullBinaryTree) IsFull() bool {
	return isFullTree(t.root)
}

// Печатаем дерево боком: справа сверху, слева снизу.
func (t *FullBinaryTree) Print(out io.Writer) {
	if t.root == nil {
		fmt.Fprintln(out, "Дерево пусто")
		return
	}
	printTreeNode(t.root, 0, out)
}

func printTreeNode(node *treeNode, depth int, out io.Writer) {
	if node == nil {
		return
	}
	printTreeNode(node.right, depth+1, out)
	fmt.Fprintln(out, strings.Repeat("    ", depth)+node.value)
	printTreeNode(node.left, depth+1, out)
}

// Отдельная запись для файла сохраняет левую и правую ветви каждого узла.
func treeToRecord(node *treeNode) *treeRecord {
	if node == nil {
		return nil
	}
	return &treeRecord{
		Value: node.value,
		Left:  treeToRecord(node.left),
		Right: treeToRecord(node.right),
	}
}

func treeFromRecord(node *treeRecord) *treeNode {
	if node == nil {
		return nil
	}
	return &treeNode{
		value: node.Value,
		left:  treeFromRecord(node.Left),
		right: treeFromRecord(node.Right),
	}
}

func (t *FullBinaryTree) Save(w io.Writer, format Format) error {
	data := snapshot{Kind: "tree", Root: treeToRecord(t.root)}
	return writeSnapshot(w, format, data)
}

func (t *FullBinaryTree) Load(r io.Reader, format Format) error {
	data, err := readSnapshot(r, format, "tree")
	if err != nil {
		return err
	}
	t.root = treeFromRecord(data.Root)
	return nil
}
