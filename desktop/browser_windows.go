//go:build windows

package main

import (
	"errors"
	"syscall"
	"unsafe"
)

func registeredBrowsers() []string {
	var out []string
	for _, name := range browserNames {
		key, _ := syscall.UTF16PtrFromString(`Software\Microsoft\Windows\CurrentVersion\App Paths\` + name)
		for _, hive := range []syscall.Handle{syscall.HKEY_CURRENT_USER, syscall.HKEY_LOCAL_MACHINE} {
			for _, view := range []uint32{0, syscall.KEY_WOW64_64KEY, syscall.KEY_WOW64_32KEY} {
				var k syscall.Handle
				if syscall.RegOpenKeyEx(hive, key, 0, syscall.KEY_QUERY_VALUE|view, &k) != nil {
					continue
				}
				var data [32768]uint16
				size := uint32(len(data) * 2)
				var typ uint32
				e := syscall.RegQueryValueEx(k, nil, nil, &typ, (*byte)(unsafe.Pointer(&data[0])), &size)
				syscall.RegCloseKey(k)
				if e != nil || size < 2 || size > uint32(len(data)*2) || size%2 != 0 {
					continue
				}
				if typ == syscall.REG_SZ {
					out = append(out, syscall.UTF16ToString(data[:size/2]))
				}
				if typ == syscall.REG_EXPAND_SZ {
					var expanded [32768]uint16
					n, _, _ := syscall.NewLazyDLL("kernel32.dll").NewProc("ExpandEnvironmentStringsW").Call(uintptr(unsafe.Pointer(&data[0])), uintptr(unsafe.Pointer(&expanded[0])), uintptr(len(expanded)))
					if n > 0 && n <= uintptr(len(expanded)) {
						out = append(out, syscall.UTF16ToString(expanded[:n]))
					}
				}
			}
		}
	}
	return out
}

// OPENFILENAMEW uses native alignment on both x86 and x64. The editor ships x64.
type openFileName struct {
	Size                         uint32
	Owner, Instance              uintptr
	Filter, CustomFilter         *uint16
	MaxCustomFilter, FilterIndex uint32
	File                         *uint16
	MaxFile                      uint32
	FileTitle                    *uint16
	MaxFileTitle                 uint32
	InitialDir, Title            *uint16
	Flags                        uint32
	FileOffset, FileExtension    uint16
	DefaultExt                   *uint16
	CustomData, Hook             uintptr
	Template                     *uint16
	Reserved                     uintptr
	Reserved2, FlagsEx           uint32
}

func chooseBrowser() (string, error) {
	title, _ := syscall.UTF16PtrFromString("MenuForge: select Chrome / Edge / Brave / Chromium executable")
	// Explicit double NUL, embedded separators (UTF16FromString rejects embedded NUL).
	filter := []uint16{}
	for _, s := range []string{"Browser executables (*.exe)", "*.exe", ""} {
		v, _ := syscall.UTF16FromString(s)
		filter = append(filter, v...)
	}
	var file [32768]uint16
	of := openFileName{Filter: &filter[0], FilterIndex: 1, File: &file[0], MaxFile: uint32(len(file)), Title: title, Flags: 0x00080000 | 0x00001000 | 0x00000800 | 0x00000008 | 0x00000004}
	of.Size = uint32(unsafe.Sizeof(of))
	r, _, _ := syscall.NewLazyDLL("comdlg32.dll").NewProc("GetOpenFileNameW").Call(uintptr(unsafe.Pointer(&of)))
	if r == 0 {
		return "", errors.New("browser selection canceled or unavailable")
	}
	return explicitBrowser(syscall.UTF16ToString(file[:]))
}
