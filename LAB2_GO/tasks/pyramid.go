package tasks

import (
	"fmt"
	"io"

	"lab2/structures"
)

const maxDimension = 1_000_000_000

func RunPyramid(input io.Reader, output io.Writer) error {
	count, err := readInteger(input)
	if err != nil || count < 1 || count > structures.MaxBlocks {
		return fmt.Errorf("ожидается количество блоков от 1 до %d", structures.MaxBlocks)
	}

	var blocks structures.Array
	for i := int64(0); i < count; i++ {
		width, widthErr := readInteger(input)
		height, heightErr := readInteger(input)
		if widthErr != nil || heightErr != nil ||
			width < 1 || width > maxDimension || height < 1 || height > maxDimension {
			return fmt.Errorf("ширина и высота блока должны быть от 1 до 10^9")
		}
		blocks.PushBack(structures.Block{Width: width, Height: height})
	}
	blocks.SortByWidth()

	// Из всех блоков одной ширины берём самый высокий.
	var total int64
	for i := 0; i < blocks.Len(); {
		block := blocks.Get(i)
		width := block.Width
		best := block.Height
		i++
		for i < blocks.Len() && blocks.Get(i).Width == width {
			if blocks.Get(i).Height > best {
				best = blocks.Get(i).Height
			}
			i++
		}
		total += best
	}
	_, err = fmt.Fprintln(output, total)
	return err
}
