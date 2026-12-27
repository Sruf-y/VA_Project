# NvM Simulator
CC      := gcc
CFLAGS  := -Wall -Wextra -O2 -Iinclude
LDFLAGS :=
TARGET  := nvm_sim
TESTBIN := test_suite
METRICSBIN := metrics

SRC     := $(wildcard src/*.c)
OBJ     := $(SRC:.c=.o)
LIBOBJ  := $(filter-out src/main.o src/metrics.o,$(OBJ))

TESTSRC := $(wildcard tests/*.c)
TESTOBJ := $(TESTSRC:.c=.o)

.PHONY: all clean run test metrics naive_metrics

all: $(TARGET)

$(TARGET): $(filter-out src/metrics.o,$(OBJ))
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(LIBOBJ) $(TESTOBJ)
	$(CC) $(CFLAGS) -o $(TESTBIN) $^ $(LDFLAGS)
	./$(TESTBIN)

metrics: $(LIBOBJ) src/metrics.o
	$(CC) $(CFLAGS) -o $(METRICSBIN) $^ $(LDFLAGS)

naive_metrics: CFLAGS += -DNAIVE_ALLOC
naive_metrics: $(LIBOBJ) src/metrics.o
	$(CC) $(CFLAGS) -o $(METRICSBIN) $^ $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJ) $(TESTOBJ) $(TARGET) $(TARGET).exe \
	      $(TESTBIN) $(TESTBIN).exe \
	      $(METRICSBIN) $(METRICSBIN).exe