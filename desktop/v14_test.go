package main

import "testing"

func TestMapLayoutClear(t *testing.T) {
	b := make([]byte, 44)
	copy(b, "SFM1")
	le.PutUint32(b[8:], 1280)
	le.PutUint32(b[12:], 720)
	le.PutUint32(b[16:], 1)
	le.PutUint32(b[28:], 80)
	le.PutUint32(b[32:], 640)
	le.PutUint32(b[36:], 320)
	le.PutUint32(b[40:], 690)
	m := &MapWidget{X: 7, Y: 15, W: 86, H: 69, Enabled: true}
	if !mapLayoutClear(b, m) {
		t.Fatal("clear map rejected")
	}
	m.H = 80
	if mapLayoutClear(b, m) {
		t.Fatal("overlap accepted")
	}
	m.Enabled = false
	if !mapLayoutClear(b, m) {
		t.Fatal("disabled map rejected")
	}
}
