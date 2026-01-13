# ccells - Vim-style console spreadsheet
# Makefile

CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -D_POSIX_C_SOURCE=200809L
LDFLAGS =

# Debug/Release flags
DEBUG_FLAGS = -g -O0 -DDEBUG
RELEASE_FLAGS = -O2 -DNDEBUG

# Default to debug build
BUILD ?= debug
ifeq ($(BUILD),release)
    CFLAGS += $(RELEASE_FLAGS)
else
    CFLAGS += $(DEBUG_FLAGS)
endif

# Source files
SRCS = src/main.c \
       src/term/termios_raw.c \
       src/term/ansi.c \
       src/input/keys.c \
       src/model/cell.c \
       src/model/sheet.c \
       src/io/format_ccells.c \
       src/io/format_csv.c \
       src/editor/modes.c \
       src/editor/render.c

# Object files
OBJDIR = build
OBJS = $(patsubst src/%.c,$(OBJDIR)/%.o,$(SRCS))

# Binary
TARGET = ccells

.PHONY: all clean debug release

all: $(TARGET)

debug:
	$(MAKE) BUILD=debug

release:
	$(MAKE) BUILD=release

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

$(OBJDIR)/%.o: src/%.c | $(OBJDIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR):
	mkdir -p $(OBJDIR)

clean:
	rm -rf $(OBJDIR) $(TARGET)

# Header dependencies (simplified)
$(OBJDIR)/main.o: src/term/termios_raw.h src/term/ansi.h src/input/keys.h \
                  src/editor/modes.h src/editor/render.h
$(OBJDIR)/term/termios_raw.o: src/term/termios_raw.h
$(OBJDIR)/term/ansi.o: src/term/ansi.h
$(OBJDIR)/input/keys.o: src/input/keys.h src/term/termios_raw.h
$(OBJDIR)/model/cell.o: src/model/cell.h
$(OBJDIR)/model/sheet.o: src/model/sheet.h src/model/cell.h
$(OBJDIR)/io/format_ccells.o: src/io/format_ccells.h src/model/sheet.h
$(OBJDIR)/editor/modes.o: src/editor/modes.h src/model/sheet.h src/input/keys.h \
                          src/io/format_ccells.h
$(OBJDIR)/editor/render.o: src/editor/render.h src/editor/modes.h src/term/ansi.h \
                           src/term/termios_raw.h

# Install
PREFIX ?= /usr/local
install: $(TARGET)
	install -d $(PREFIX)/bin
	install -m 755 $(TARGET) $(PREFIX)/bin/

# Create sample file
sample:
	@echo "CCELLS 1" > sample.ccells
	@echo "# Sample spreadsheet" >> sample.ccells
	@echo "0 0 TEXT \"Name\" STYLE=none" >> sample.ccells
	@echo "0 1 TEXT \"Age\" STYLE=none" >> sample.ccells
	@echo "0 2 TEXT \"Score\" STYLE=none" >> sample.ccells
	@echo "1 0 TEXT \"Alice\" STYLE=none" >> sample.ccells
	@echo "1 1 INT 30 STYLE=none" >> sample.ccells
	@echo "1 2 FLOAT 95.5 STYLE=none" >> sample.ccells
	@echo "2 0 TEXT \"Bob\" STYLE=none" >> sample.ccells
	@echo "2 1 INT 25 STYLE=none" >> sample.ccells
	@echo "2 2 FLOAT 87.3 STYLE=none" >> sample.ccells
	@echo "3 0 TEXT \"Active\" STYLE=none" >> sample.ccells
	@echo "3 1 BOOL true STYLE=none" >> sample.ccells
	@echo "Created sample.ccells"

.PHONY: install sample

