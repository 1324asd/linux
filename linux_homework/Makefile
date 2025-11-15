CC = gcc
CFLAGS = -O2 -Wall -Wextra -std=c11
LDFLAGS =

PREFIX ?= /usr/local
SBINDIR = $(PREFIX)/sbin
BINDIR = $(PREFIX)/bin

BUILD_DIR = build
SRC_DIR = src
INCLUDE_DIR = include

SERV_SRC = $(SRC_DIR)/mines_server.c $(SRC_DIR)/game_logic.c
LEAD_SRC = $(SRC_DIR)/leaderboard_daemon.c
CLI_SRC  = $(SRC_DIR)/proxxctl.c

SERV_BIN = $(BUILD_DIR)/mines_server
LEAD_BIN = $(BUILD_DIR)/leaderboardd
CLI_BIN  = $(BUILD_DIR)/proxxctl

all: $(SERV_BIN) $(LEAD_BIN) $(CLI_BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(SERV_BIN): $(BUILD_DIR) $(SERV_SRC) $(INCLUDE_DIR)/protocol.h
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) -o $@ $(SERV_SRC) $(LDFLAGS)

$(LEAD_BIN): $(BUILD_DIR) $(LEAD_SRC) $(INCLUDE_DIR)/protocol.h
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) -o $@ $(LEAD_SRC) $(LDFLAGS)

$(CLI_BIN): $(BUILD_DIR) $(CLI_SRC) $(INCLUDE_DIR)/protocol.h
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) -o $@ $(CLI_SRC) $(LDFLAGS)

install: all
	install -d $(DESTDIR)/$(SBINDIR)
	install -d $(DESTDIR)/$(BINDIR)
	install -m 0755 $(SERV_BIN) $(DESTDIR)/$(SBINDIR)/
	install -m 0755 $(LEAD_BIN) $(DESTDIR)/$(SBINDIR)/
	install -m 0755 $(CLI_BIN)  $(DESTDIR)/$(BINDIR)/

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all install clean


