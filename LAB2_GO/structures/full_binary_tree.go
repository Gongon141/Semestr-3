package structures

import (
	"fmt"
	"io"
	"strconv"
)

// Узел хранит значение и две ссылки на детей.
type TreeNode struct {
	value string
	left  *TreeNode
	right *TreeNode
}

type FullBinaryTree struct {
	root *TreeNode
}

func (tree *FullBinaryTree) InsertSearchValue(value int64) {
	if tree.root == nil {
		tree.root = &TreeNode{value: strconv.FormatInt(value, 10)}
		return
	}

	// Сравниваем значения как числа и спускаемся до свободной ветви.
	current := tree.root
	for {
		number, _ := strconv.ParseInt(current.value, 10, 64)
		if value < number {
			if current.left == nil {
				current.left = &TreeNode{value: strconv.FormatInt(value, 10)}
				return
			}
			current = current.left
		} else if value > number {
			if current.right == nil {
				current.right = &TreeNode{value: strconv.FormatInt(value, 10)}
				return
			}
			current = current.right
		} else {
			return
		}
	}
}

func (tree *FullBinaryTree) PrintForks(output io.Writer) error {
	first := true
	printForks(tree.root, output, &first)
	_, err := fmt.Fprintln(output)
	return err
}

func printForks(node *TreeNode, output io.Writer, first *bool) {
	if node == nil {
		return
	}
	// Обход «лево, узел, право» даёт вывод по возрастанию.
	printForks(node.left, output, first)
	if node.left != nil && node.right != nil {
		if !*first {
			fmt.Fprint(output, " ")
		}
		fmt.Fprint(output, node.value)
		*first = false
	}
	printForks(node.right, output, first)
}
