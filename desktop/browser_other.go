//go:build !windows

package main

import "errors"

func registeredBrowsers() []string   { return nil }
func chooseBrowser() (string, error) { return "", errors.New("use --browser to choose a browser") }
