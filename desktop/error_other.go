//go:build !windows

package main

func showError(e error)                 {}
func launchNotice(done <-chan struct{}) {}
