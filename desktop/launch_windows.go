//go:build windows

package main

import (
	"runtime"
	"syscall"
	"time"
	"unsafe"
)

// A non-activating, text-only system window while Chromium starts.
// Own and pump the window on a single OS thread. No UI library dependency.
func launchNotice(done <-chan struct{}) {
	runtime.LockOSThread()
	defer runtime.UnlockOSThread()
	user := syscall.NewLazyDLL("user32.dll")
	metric := user.NewProc("GetSystemMetrics")
	w, _, _ := metric.Call(0)
	h, _, _ := metric.Call(1)
	class, _ := syscall.UTF16PtrFromString("STATIC")
	label, _ := syscall.UTF16PtrFromString("MenuForge   •   Starting the editor…")
	hwnd, _, _ := user.NewProc("CreateWindowExW").Call(0x08000080, uintptr(unsafe.Pointer(class)), uintptr(unsafe.Pointer(label)), 0x80800201, (w-380)/2, (h-72)/2, 380, 72, 0, 0, 0, 0)
	runtime.KeepAlive(class)
	runtime.KeepAlive(label)
	if hwnd == 0 {
		return
	}
	defer user.NewProc("DestroyWindow").Call(hwnd)
	user.NewProc("ShowWindow").Call(hwnd, 4)
	user.NewProc("UpdateWindow").Call(hwnd)
	peek, dispatch := user.NewProc("PeekMessageW"), user.NewProc("DispatchMessageW")
	var msg [8]uintptr
	tick := time.NewTicker(35 * time.Millisecond)
	defer tick.Stop()
	for {
		select {
		case <-done:
			return
		case <-tick.C:
			for {
				ok, _, _ := peek.Call(uintptr(unsafe.Pointer(&msg)), hwnd, 0, 0, 1)
				if ok == 0 {
					break
				}
				dispatch.Call(uintptr(unsafe.Pointer(&msg)))
			}
		}
	}
}
