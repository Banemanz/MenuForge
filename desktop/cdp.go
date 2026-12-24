package main

import (
	"bufio"
	"context"
	"crypto/rand"
	"crypto/sha1"
	"encoding/base64"
	"encoding/binary"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net"
	"net/http"
	"net/url"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"time"
)

// Minimal loopback WebSocket for DevTools only. No external dependencies.
type cdp struct {
	net.Conn
	rd *bufio.Reader
	id int
}

func connectCDP(raw string) (*cdp, error) {
	u, e := url.Parse(raw)
	if e != nil {
		return nil, e
	}
	if u.Scheme != "ws" || (u.Hostname() != "127.0.0.1" && u.Hostname() != "localhost") {
		return nil, errors.New("DevTools must be loopback")
	}
	c, e := net.DialTimeout("tcp", u.Host, 5*time.Second)
	if e != nil {
		return nil, e
	}
	ok := false
	defer func() {
		if !ok {
			c.Close()
		}
	}()
	c.SetDeadline(time.Now().Add(10 * time.Second))
	var nonce [16]byte
	if _, e = rand.Read(nonce[:]); e != nil {
		return nil, e
	}
	key := base64.StdEncoding.EncodeToString(nonce[:])
	fmt.Fprintf(c, "GET %s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n", u.RequestURI(), u.Host, key)
	rd := bufio.NewReader(c)
	r, e := http.ReadResponse(rd, &http.Request{Method: "GET"})
	if e != nil {
		return nil, e
	}
	sum := sha1.Sum([]byte(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"))
	if r.StatusCode != 101 || r.Header.Get("Sec-WebSocket-Accept") != base64.StdEncoding.EncodeToString(sum[:]) {
		return nil, errors.New("DevTools websocket handshake failed")
	}
	ok = true
	return &cdp{Conn: c, rd: rd}, nil
}
func (c *cdp) frame(op byte, b []byte) error {
	h := []byte{0x80 | op}
	n := len(b)
	switch {
	case n < 126:
		h = append(h, byte(n)|128)
	case n <= 65535:
		h = append(h, 254, byte(n>>8), byte(n))
	default:
		h = append(h, 255)
		h = binary.BigEndian.AppendUint64(h, uint64(n))
	}
	var m [4]byte
	if _, e := rand.Read(m[:]); e != nil {
		return e
	}
	h = append(h, m[:]...)
	for i, v := range b {
		h = append(h, v^m[i%4])
	}
	_, e := io.Copy(c, strings.NewReader(string(h)))
	return e
}
func (c *cdp) message() ([]byte, error) {
	var result []byte
	started := false
	for {
		var h [2]byte
		if _, e := io.ReadFull(c.rd, h[:]); e != nil {
			return nil, e
		}
		op := h[0] & 15
		if h[0]&0x70 != 0 || h[1]&128 != 0 {
			return nil, errors.New("invalid DevTools frame")
		}
		n := uint64(h[1] & 127)
		if n == 126 {
			var b [2]byte
			if _, e := io.ReadFull(c.rd, b[:]); e != nil {
				return nil, e
			}
			n = uint64(binary.BigEndian.Uint16(b[:]))
		} else if n == 127 {
			var b [8]byte
			if _, e := io.ReadFull(c.rd, b[:]); e != nil {
				return nil, e
			}
			n = binary.BigEndian.Uint64(b[:])
		}
		if n > 128<<20 || uint64(len(result))+n > 128<<20 {
			return nil, errors.New("DevTools response too large")
		}
		b := make([]byte, int(n))
		if _, e := io.ReadFull(c.rd, b); e != nil {
			return nil, e
		}
		switch op {
		case 8:
			return nil, io.EOF
		case 9:
			if e := c.frame(10, b); e != nil {
				return nil, e
			}
			continue
		case 10:
			continue
		case 1:
			if started {
				return nil, errors.New("unexpected text frame")
			}
			started = true
		case 0:
			if !started {
				return nil, errors.New("unexpected continuation")
			}
		default:
			return nil, errors.New("unsupported websocket frame")
		}
		result = append(result, b...)
		if h[0]&128 != 0 {
			return result, nil
		}
	}
}
func (c *cdp) call(method string, params any, out any) error {
	c.id++
	id := c.id
	c.SetDeadline(time.Now().Add(45 * time.Second))
	b, e := json.Marshal(map[string]any{"id": id, "method": method, "params": params})
	if e != nil {
		return e
	}
	if e = c.frame(1, b); e != nil {
		return e
	}
	for {
		b, e = c.message()
		if e != nil {
			return e
		}
		var r struct {
			ID     int             `json:"id"`
			Result json.RawMessage `json:"result"`
			Error  json.RawMessage `json:"error"`
		}
		if e = json.Unmarshal(b, &r); e != nil {
			return e
		}
		if r.ID != id {
			continue
		}
		if len(r.Error) > 0 {
			return fmt.Errorf("%s: %s", method, r.Error)
		}
		if out != nil {
			return json.Unmarshal(r.Result, out)
		}
		return nil
	}
}
func (c *cdp) eval(expr string, out any) error {
	var r struct {
		Result struct {
			Value json.RawMessage `json:"value"`
		} `json:"result"`
		Exception json.RawMessage `json:"exceptionDetails"`
	}
	e := c.call("Runtime.evaluate", map[string]any{"expression": expr, "awaitPromise": true, "returnByValue": true}, &r)
	if e != nil {
		return e
	}
	if len(r.Exception) > 0 {
		return fmt.Errorf("page evaluation: %s", r.Exception)
	}
	if out != nil {
		return json.Unmarshal(r.Result.Value, out)
	}
	return nil
}
func openRenderer(ctx context.Context, browser string, w, h int) (*cdp, func(), error) {
	profile, e := os.MkdirTemp("", "menuforge-render-")
	if e != nil {
		return nil, nil, e
	}
	args := []string{"--headless=new", "--remote-debugging-port=0", "--remote-debugging-address=127.0.0.1", "--user-data-dir=" + profile, "--disable-background-networking", "--disable-extensions", "--no-first-run", "--no-default-browser-check", "--disable-sync", "--disable-component-update", "--disable-gpu", "--hide-scrollbars", "about:blank"}
	if os.Getenv("MENUFORGE_NO_SANDBOX") == "1" {
		args = append(args, "--no-sandbox")
	}
	cmd := exec.CommandContext(ctx, browser, args...)
	if e = cmd.Start(); e != nil {
		os.RemoveAll(profile)
		return nil, nil, e
	}
	done := make(chan struct{})
	go func() { cmd.Wait(); close(done) }()
	var conn *cdp
	clean := func() {
		if conn != nil {
			conn.Close()
		}
		cmd.Process.Kill()
		<-done
		os.RemoveAll(profile)
	}
	fail := func(e error) (*cdp, func(), error) { clean(); return nil, nil, e }
	var port string
	for i := 0; i < 150; i++ {
		if b, e := os.ReadFile(filepath.Join(profile, "DevToolsActivePort")); e == nil {
			port = strings.Split(string(b), "\n")[0]
			break
		}
		select {
		case <-ctx.Done():
			return fail(ctx.Err())
		case <-done:
			return fail(errors.New("browser exited"))
		case <-time.After(100 * time.Millisecond):
		}
	}
	if port == "" {
		return fail(errors.New("DevTools port unavailable"))
	}
	client := http.Client{Timeout: 5 * time.Second}
	req, _ := http.NewRequest("PUT", "http://127.0.0.1:"+port+"/json/new?about:blank", nil)
	res, e := client.Do(req)
	if e != nil {
		return fail(e)
	}
	var target struct {
		WS string `json:"webSocketDebuggerUrl"`
	}
	e = json.NewDecoder(res.Body).Decode(&target)
	res.Body.Close()
	if e != nil {
		return fail(e)
	}
	conn, e = connectCDP(target.WS)
	if e != nil {
		return fail(e)
	}
	if e = conn.call("Page.enable", map[string]any{}, nil); e != nil {
		return fail(e)
	}
	if e = conn.call("Network.enable", map[string]any{}, nil); e != nil {
		return fail(e)
	}
	if e = conn.call("Network.emulateNetworkConditions", map[string]any{"offline": true, "latency": 0, "downloadThroughput": 0, "uploadThroughput": 0}, nil); e != nil {
		return fail(e)
	}
	if e = conn.call("Emulation.setDeviceMetricsOverride", map[string]any{"width": w, "height": h, "deviceScaleFactor": 1, "mobile": false}, nil); e != nil {
		return fail(e)
	}
	return conn, clean, nil
}
