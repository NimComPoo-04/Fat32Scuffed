CC = gcc
CFLAGS = -Wall -Wextra -ggdb -std=c11 -D_POSIX_SOURCE

# this is for testing perposes
RANDOM_DATA_FILE = data/random_data
DISK_DATA_FILE   = data/disk_data
TEST_FILE        = data/graphs.tex

CFLAGS += -DRANDOM_DATA_FILE=\"$(RANDOM_DATA_FILE)\"
CFLAGS += -DDISK_DATA_FILE=\"$(DISK_DATA_FILE)\"
CFLAGS += -DTEST_FILE=\"$(TEST_FILE)\"

all: fat

fat: $(wildcard *.c)
	$(CC) $(CFLAGS) -o $@ $^

test: fat
	@./fat test

gen_random_disk:
	mkdir -p $(dir $(RANDOM_DATA_FILE))
	touch $(RANDOM_DATA_FILE)
	truncate -s 4K $(RANDOM_DATA_FILE)
	shred $(RANDOM_DATA_FILE)

gen_fs_disk:
	mkdir -p $(dir $(DISK_DATA_FILE))
	touch $(DISK_DATA_FILE)
	truncate -s 42M $(DISK_DATA_FILE)
	mkfs.fat -F 32 $(DISK_DATA_FILE)
