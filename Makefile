print-%: ; @echo $($*)

CC = gcc
LD = gcc

BIN = bin
OUT = $(BIN)/game

SRC = $(shell find src -name "*.c")
OBJ = $(SRC:%.c=$(BIN)/%.o)
DEP = $(SRC:%.c=$(BIN)/%.d)

INCFLAGS = -iquotesrc
CCFLAGS  = -std=c2x -O2 -g \
           -Wall -Wextra -Wpedantic -Wfloat-equal \
           -Wstrict-aliasing -Wswitch-default -Wformat=2 \
           -Wno-newline-eof -Wno-unused-parameter

LDFLAGS = -lm

UNAME := $(shell uname -s)
ifeq ($(UNAME),Darwin)
	CC = $(shell brew --prefix llvm)/bin/clang
	LD = $(shell brew --prefix llvm)/bin/clang
	INCFLAGS += -Ilib/SDL/include
	LDFLAGS += $(shell $(BIN)/sdl/sdl2-config --prefix=$(BIN) --static-libs)
else ifeq ($(UNAME),Linux)
	LDFLAGS += -lSDL2 -lSDL2_image
endif

-include $(DEP)

$(BIN)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) -MMD -c $(CCFLAGS) $(INCFLAGS) $< -o $@

doom: $(OBJ)
	$(LD) -o $(OUT) $(OBJ) $(LDFLAGS)

# Build and run (ensures execution from project root)
run: doom
	@./$(OUT)

# Legacy target - now calls run
all: run

clean:
	rm -rf $(BIN)
