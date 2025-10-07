// Read a 32-bit register from /dev/mem using a hex offset.
//
// Usage (as root):
//   ./peek 0x10          # reads *(uint32_t*)(PHYS_BASE + 0x10)
//
// Notes:
// - PHYS_BASE should be set to the peripheral's physical base address.
// - The program mmaps a fixed-size window and reads a single 32-bit value.
// - Offset must be 4-byte aligned (uint32_t).
// - Build: gcc -O2 -Wall -Wextra -o peek peek.c

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

#define PHYS_BASE  0x400000000ULL   // <-- set this to your device's physical base address
#define MAP_SIZE   65536UL          // mapping window (must be a multiple of system page size)
#define MAP_MASK   (MAP_SIZE - 1)

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <hex_offset>\n", argv[0]);
        fprintf(stderr, "Example: %s 0x10\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Parse the offset as hex (accepts 0x prefix or plain hex)
    char *endp = NULL;
    errno = 0;
    unsigned long long offs_ull = strtoull(argv[1], &endp, 0); // base 0 => auto-detect
    if (errno != 0 || endp == argv[1] || *endp != '\0') {
        perror("invalid offset");
        return EXIT_FAILURE;
    }
    if ((offs_ull & 0x3ULL) != 0) {
        fprintf(stderr, "Error: offset 0x%llx is not 4-byte aligned\n", offs_ull);
        return EXIT_FAILURE;
    }

    const uint64_t offset = (uint64_t)offs_ull;
    const uint64_t phys_addr = PHYS_BASE + offset;

    // Open /dev/mem for read/write so the mapping allows reads (and writes if needed later)
    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd == -1) {
        perror("open /dev/mem");
        return EXIT_FAILURE;
    }

    // Map a window that covers phys_addr. mmap() requires a page-aligned offset.
    const off_t map_off = (off_t)(phys_addr & ~((uint64_t)MAP_MASK));
    void *map_base = mmap(NULL, MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, map_off);
    if (map_base == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return EXIT_FAILURE;
    }

    // Compute the virtual address for the target register within the window
    const size_t page_off = (size_t)(phys_addr & MAP_MASK);
    volatile uint32_t *reg = (volatile uint32_t *)((uint8_t *)map_base + page_off);

    // Read the value
    uint32_t value = *reg;

    printf("Read [phys=0x%016" PRIx64 ", offset=0x%08" PRIx64 "] => 0x%08" PRIx32 "\n",
           phys_addr, offset, value);

    // Cleanup
    if (munmap(map_base, MAP_SIZE) != 0) {
        perror("munmap");
        // continue to close fd even if unmap fails
    }
    close(fd);
    return EXIT_SUCCESS;
}

