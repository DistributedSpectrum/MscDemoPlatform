// Write a 32-bit register via /dev/mem using a hex offset and value.
//
// Usage (as root):
//   ./poke 0x10 0xDEADBEEF   # writes 0xDEADBEEF to *(uint32_t*)(PHYS_BASE + 0x10)
//
// Notes:
// - PHYS_BASE must be set to your device's physical base address.
// - Offset must be 4-byte aligned.
// - Build: gcc -O2 -Wall -Wextra -o poke poke.c

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

#define PHYS_BASE  0x400000000ULL   // <-- set this to your device's physical base address
#define MAP_SIZE   65536UL          // mapping window (power of two, >= page size)
#define MAP_MASK   (MAP_SIZE - 1)

static int parse_ull(const char *s, unsigned long long *out) {
    char *endp = NULL;
    errno = 0;
    unsigned long long v = strtoull(s, &endp, 0); // base 0: auto 0x/0 prefixes
    if (errno != 0 || endp == s || *endp != '\0') return -1;
    *out = v;
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <hex_offset> <hex_value>\n", argv[0]);
        fprintf(stderr, "Example: %s 0x10 0xDEADBEEF\n", argv[0]);
        return EXIT_FAILURE;
    }

    unsigned long long offs_ull, val_ull;
    if (parse_ull(argv[1], &offs_ull) != 0) {
        perror("invalid offset");
        return EXIT_FAILURE;
    }
    if (parse_ull(argv[2], &val_ull) != 0) {
        perror("invalid value");
        return EXIT_FAILURE;
    }

    if ((offs_ull & 0x3ULL) != 0) {
        fprintf(stderr, "Error: offset 0x%llx is not 4-byte aligned\n", offs_ull);
        return EXIT_FAILURE;
    }
    if (val_ull > 0xFFFFFFFFULL) {
        fprintf(stderr, "Error: value 0x%llx does not fit in 32 bits\n", val_ull);
        return EXIT_FAILURE;
    }

    const uint64_t offset    = (uint64_t)offs_ull;
    const uint32_t value     = (uint32_t)val_ull;
    const uint64_t phys_addr = PHYS_BASE + offset;

    // Open /dev/mem read/write, synchronous
    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd == -1) {
        perror("open /dev/mem");
        return EXIT_FAILURE;
    }

    // Map a window containing phys_addr (offset must be page-aligned)
    const off_t map_off = (off_t)(phys_addr & ~((uint64_t)MAP_MASK));
    void *map_base = mmap(NULL, MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, map_off);
    if (map_base == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return EXIT_FAILURE;
    }

    // Pointer to the target register within the mapping
    const size_t page_off = (size_t)(phys_addr & MAP_MASK);
    volatile uint32_t *reg = (volatile uint32_t *)((uint8_t *)map_base + page_off);

    // Optional: read old value for diagnostics
    uint32_t old = *reg;

    // Write the new value
    *reg = value;

    // Ensure the write is visible before proceeding (conservative barrier)
    __sync_synchronize();

    // Optional: read back to confirm
    uint32_t rdback = *reg;

    printf("Write [phys=0x%016" PRIx64 ", offset=0x%08" PRIx64 "] "
           "0x%08" PRIx32 " (was 0x%08" PRIx32 ", readback 0x%08" PRIx32 ")\n",
           phys_addr, offset, value, old, rdback);

    // Clean up
    if (munmap(map_base, MAP_SIZE) != 0) {
        perror("munmap");
        // still close fd
    }
    close(fd);
    return EXIT_SUCCESS;
}

