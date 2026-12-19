PREFIX ?= $(HOME)/.local

oxygen-bridge: oxygen-bridge.c
	$(CC) -O2 -Wall -o $@ $< -lasound

install: oxygen-bridge
	install -Dm755 oxygen-bridge $(PREFIX)/bin/oxygen-bridge
	install -Dm644 oxygen-bridge.service $(HOME)/.config/systemd/user/oxygen-bridge.service

clean:
	rm -f oxygen-bridge

.PHONY: install clean
