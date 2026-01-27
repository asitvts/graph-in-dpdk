APP = graph
SRC = graph.c

PKGCONF = pkg-config

# Default to production build
CFLAGS  += -O3 $(shell $(PKGCONF) --cflags libdpdk)
LDFLAGS += $(shell $(PKGCONF) --libs libdpdk)

# Optional flag for debugging
DEBUG ?= 0

# If DEBUG is set to 1, include debug flags
ifeq ($(DEBUG), 1)
  CFLAGS += -g -O0  # Include debugging symbols and disable optimizations for easier debugging
endif

$(APP): $(SRC) Makefile
	$(CC) $(CFLAGS) $(SRC) -o $(APP) $(LDFLAGS)

clean:
	rm -f $(APP)