package main

import (
	"context"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"time"
)

// The browser never supplies the overwrite destination. Bind it only after
// opening a verified workspace or completing a normal export.
type saveTarget struct {
	Root, Revision string
	Width, Height  int
}

func bindSaveTarget(root string) (saveTarget, error) {
	abs, e := filepath.Abs(root)
	if e != nil {
		return saveTarget{}, e
	}
	root, e = filepath.EvalSymlinks(abs)
	if e != nil {
		return saveTarget{}, e
	}
	if !strings.EqualFold(filepath.Base(root), "menuforge") {
		return saveTarget{}, errors.New("save requires a menuforge directory")
	}
	raw, e := boundedFile(filepath.Join(root, "theme.json"), 128<<20)
	if e != nil {
		return saveTarget{}, e
	}
	meta, e := boundedFile(filepath.Join(root, "41", "layout.sfm"), 264)
	if e != nil || len(meta) < 24 || string(meta[:4]) != "SFM1" {
		return saveTarget{}, errors.New("missing workspace resolution")
	}
	return saveTarget{root, hash(raw), int(le.Uint32(meta[8:])), int(le.Uint32(meta[12:]))}, nil
}
func (target saveTarget) check() error {
	if target.Root == "" {
		return errors.New("open a workspace or export one first")
	}
	now, e := bindSaveTarget(target.Root)
	if e != nil || now != target {
		return errors.New("workspace changed on disk, reopen before saving")
	}
	return nil
}

// An exclusive lock prevents two cooperating editor processes from publishing
// to the same workspace at once. A crash leaves the lock for manual recovery.
func acquireWorkspaceSave(root string) (func(), error) {
	path := filepath.Join(root, ".menuforge-save.lock")
	f, err := os.OpenFile(path, os.O_WRONLY|os.O_CREATE|os.O_EXCL, 0600)
	if os.IsExist(err) {
		return nil, errors.New("workspace save already active; if the editor crashed, verify backups and remove .menuforge-save.lock with both editors closed")
	}
	if err != nil {
		return nil, err
	}
	if _, err = fmt.Fprintf(f, "pid=%d\nstarted=%s\n", os.Getpid(), time.Now().Format(time.RFC3339)); err != nil {
		f.Close()
		os.Remove(path)
		return nil, err
	}
	if err = f.Close(); err != nil {
		os.Remove(path)
		return nil, err
	}
	return func() { _ = os.Remove(path) }, nil
}

func saveWorkspace(ctx context.Context, browser string, target saveTarget, theme Theme, imp Imported) (string, error) {
	if e := target.check(); e != nil {
		return "", e
	}
	release, e := acquireWorkspaceSave(target.Root)
	if e != nil {
		return "", e
	}
	defer release()
	if e := target.check(); e != nil {
		return "", e
	}
	if _, e := reopenWorkspace(target.Root); e != nil {
		return "", fmt.Errorf("verify original: %w", e)
	}
	parent := filepath.Dir(target.Root)
	temp, e := os.MkdirTemp(parent, ".menuforge-save-")
	if e != nil {
		return "", e
	}
	keepStage := false
	defer func() {
		if !keepStage {
			os.RemoveAll(temp)
		}
	}()
	staged, e := compileWorkspace(ctx, browser, temp, theme, imp, target.Width, target.Height, true)
	if e != nil {
		return "", e
	}
	if _, e = reopenWorkspace(staged); e != nil {
		return "", fmt.Errorf("verify replacement: %w", e)
	}
	if e = ctx.Err(); e != nil {
		return "", e
	}
	if e = target.check(); e != nil {
		return "", e
	}
	// Recheck generated files as well as the theme revision after compilation.
	if _, e := reopenWorkspace(target.Root); e != nil {
		return "", fmt.Errorf("workspace changed while compiling: %w", e)
	}
	if e = ctx.Err(); e != nil {
		return "", e
	}
	backup, err := replaceGenerated(target.Root, staged, os.Rename)
	if err != nil && backup != "" {
		keepStage = true
		return backup, fmt.Errorf("%w; staged workspace retained at %s", err, staged)
	}
	return backup, err
}

// Publish by swapping the generated items only. The running Windows EXE,
// browser, custom INI and other root files are never renamed or opened for write.
func replaceGenerated(root, staged string, move func(string, string) error) (string, error) {
	backup, e := os.MkdirTemp(filepath.Dir(root), "menuforge-backup-"+time.Now().Format("20060102-150405")+"-")
	if e != nil {
		return "", e
	}
	type operation struct{ src, dst string }
	var done []operation
	revert := func(cause error) (string, error) {
		var rollback error
		for i := len(done) - 1; i >= 0; i-- {
			op := done[i]
			if err := os.Rename(op.dst, op.src); err != nil {
				rollback = errors.Join(rollback, err)
			}
		}
		if rollback != nil {
			return backup, fmt.Errorf("%v. Recovery needed from %s: %w", cause, backup, rollback)
		}
		os.Remove(backup)
		return "", fmt.Errorf("save rolled back: %w", cause)
	}
	names := []string{"index.html", "menu_table.bin", "cursor.hcr", "cursor.txd", "reference", "INSTALL.txt", "For AI HTML"}
	for i := 0; i < 44; i++ {
		names = append(names, fmt.Sprintf("%02d", i))
	}
	names = append(names, "manifest.json", "theme.json")
	for _, name := range names {
		current := filepath.Join(root, name)
		next := filepath.Join(staged, name)
		for _, op := range []operation{{current, filepath.Join(backup, name)}, {next, current}} {
			st, err := os.Lstat(op.src)
			if os.IsNotExist(err) {
				continue
			}
			if err != nil {
				return revert(err)
			}
			if st.Mode()&os.ModeSymlink != 0 {
				return revert(errors.New("refusing a linked workspace component"))
			}
			if err = move(op.src, op.dst); err != nil {
				return revert(err)
			}
			done = append(done, op)
		}
	}
	return backup, nil
}
