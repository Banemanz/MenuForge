package main

import "testing"

func TestExtensionLayout(t *testing.T) {
	v := referenceTheme().Pages["33"]
	h := widgetLayout(native.Pages[33], v)
	b := make([]byte, 44)
	copy(b, "SFM1")
	le.PutUint32(b[8:], 1280)
	le.PutUint32(b[12:], 720)
	le.PutUint32(b[16:], 1)
	le.PutUint32(b[28:], 100)
	le.PutUint32(b[32:], 100)
	le.PutUint32(b[36:], 500)
	le.PutUint32(b[40:], 200)
	if !extensionLayoutClear(b, h) {
		t.Fatal("clear region rejected")
	}
	le.PutUint32(b[32:], 640)
	le.PutUint32(b[40:], 690)
	if extensionLayoutClear(b, h) {
		t.Fatal("overlap accepted")
	}
}
