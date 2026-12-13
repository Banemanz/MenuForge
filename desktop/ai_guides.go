package main

import (
	"io/fs"
	"os"
	"path/filepath"
)

// The embedded directory is the single source of the portable editing guide.
func exportAIGuides(root string) error {
	const name = "For AI HTML"
	dir := filepath.Join(root, name)
	if err := os.Mkdir(dir, 0755); err != nil {
		return err
	}
	files, err := fs.ReadDir(web, "web/"+name)
	if err != nil {
		return err
	}
	for _, file := range files {
		if file.IsDir() {
			continue
		}
		data, err := web.ReadFile("web/"+name+"/"+file.Name())
		if err != nil {
			return err
		}
		if err := write(filepath.Join(dir, file.Name()), data); err != nil {
			return err
		}
	}
	return nil
}
