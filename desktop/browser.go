package main

import (
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
)

var browserNames = []string{"msedge.exe", "chrome.exe", "chromium.exe", "brave.exe", "vivaldi.exe", "opera.exe"}

// Explicit selections are authoritative, never silently replaced with another browser.
func explicitBrowser(raw string) (string, error) {
	p := strings.Trim(strings.TrimSpace(raw), `"`)
	if p == "" {
		return "", errors.New("empty browser path")
	}
	resolved, e := exec.LookPath(p)
	if e != nil {
		return "", fmt.Errorf("browser executable not found: %s: %w", p, e)
	}
	return filepath.Abs(resolved)
}
func browserCandidates(bases []string, appDir string) []string {
	var out []string
	// Portable installations and Chrome for Testing are common on LTSC.
	for _, sub := range []string{"", "browser", "chromium", "chrome-win64", "chrome-win32", "browser/chrome-win64", "browser/chrome-win32"} {
		if appDir != "" {
			for _, n := range browserNames {
				out = append(out, filepath.Join(appDir, sub, n))
			}
		}
	}
	for _, base := range bases {
		if base == "" {
			continue
		}
		for _, sub := range []string{"Microsoft/Edge/Application/msedge.exe", "Microsoft/Edge Beta/Application/msedge.exe", "Microsoft/Edge Dev/Application/msedge.exe", "Microsoft/Edge SxS/Application/msedge.exe", "Google/Chrome/Application/chrome.exe", "Google/Chrome Beta/Application/chrome.exe", "Google/Chrome SxS/Application/chrome.exe", "Chromium/Application/chrome.exe", "Chromium/Application/chromium.exe", "BraveSoftware/Brave-Browser/Application/brave.exe", "Vivaldi/Application/vivaldi.exe", "Programs/Opera/opera.exe", "Opera/opera.exe", "Programs/Opera GX/opera.exe"} {
			out = append(out, filepath.Join(base, sub))
		}
	}
	return out
}
func firstBrowser(paths []string) string {
	for _, p := range paths {
		p = strings.Trim(strings.TrimSpace(p), `"`)
		if p == "" || !filepath.IsAbs(p) {
			continue
		}
		if st, e := os.Stat(p); e == nil && st.Mode().IsRegular() {
			return p
		}
	}
	return ""
}
func preferenceFile() string {
	dir, e := os.UserConfigDir()
	if e != nil {
		return ""
	}
	return filepath.Join(dir, "Hudimizer", "browser-path.txt")
}
func rememberBrowser(p string) error {
	file := preferenceFile()
	if file == "" {
		return errors.New("user config unavailable")
	}
	if e := os.MkdirAll(filepath.Dir(file), 0700); e != nil {
		return e
	}
	return os.WriteFile(file, []byte(p+"\n"), 0600)
}
func browserPath() (string, error) {
	if p := os.Getenv("HUDIMIZER_BROWSER"); p != "" {
		return explicitBrowser(p)
	}
	if file := preferenceFile(); file != "" {
		if b, e := os.ReadFile(file); e == nil && len(b) < 65536 {
			if p := firstBrowser([]string{string(b)}); p != "" {
				return p, nil
			}
		}
	}
	exe, _ := os.Executable()
	dir := filepath.Dir(exe)
	bases := []string{os.Getenv("ProgramFiles(x86)"), os.Getenv("ProgramFiles"), os.Getenv("ProgramW6432"), os.Getenv("LOCALAPPDATA")}
	// Registry entries honor nonstandard drive/install locations and per-user installs.
	if p := firstBrowser(registeredBrowsers()); p != "" {
		return p, nil
	}
	if p := firstBrowser(browserCandidates(bases, dir)); p != "" {
		return p, nil
	}
	for _, n := range append(append([]string{}, browserNames...), "msedge", "chrome", "chromium", "google-chrome", "brave-browser", "vivaldi", "opera") {
		if p, e := exec.LookPath(n); e == nil {
			return filepath.Abs(p)
		}
	}
	return "", errors.New("No supported Chromium-based browser found. Choose an installed browser executable (Chrome, Edge, Brave, Vivaldi or Chromium), or place a portable Chromium under browser/ next to HudimizerEditor.exe. You can also use --browser or HUDIMIZER_BROWSER. Firefox alone cannot compile the current theme format.")
}
