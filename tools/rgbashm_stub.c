/**
 * Minimal rgbashm filter stub for pqiv |.shm testing.
 *
 * Reads PQIV_SHM_NAME, maps the segment, increments every pixel byte by 1,
 * sets status to done_ok, and exits 0.
 */

#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#define RGBASHM_HEADER_SIZE 32

static uint32_t read_u32(const uint8_t *base, size_t offset) {
	return (uint32_t)base[offset]
		| ((uint32_t)base[offset + 1] << 8)
		| ((uint32_t)base[offset + 2] << 16)
		| ((uint32_t)base[offset + 3] << 24);
}

int main(void) {
	const char *name = getenv("PQIV_SHM_NAME");
	if(name == NULL || name[0] == '\0') {
		fprintf(stderr, "rgbashm_stub: PQIV_SHM_NAME is not set\n");
		return 1;
	}

	int fd = shm_open(name, O_RDWR, 0);
	if(fd < 0) {
		perror("rgbashm_stub: shm_open");
		return 1;
	}

	struct stat st;
	if(fstat(fd, &st) != 0) {
		perror("rgbashm_stub: fstat");
		close(fd);
		return 1;
	}

	size_t segment_size = (size_t)st.st_size;
	uint8_t *mapped = mmap(NULL, segment_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	close(fd);
	if(mapped == MAP_FAILED) {
		perror("rgbashm_stub: mmap");
		return 1;
	}

	if(memcmp(mapped, "rgbashm", 7) != 0 || mapped[7] != '\0') {
		fprintf(stderr, "rgbashm_stub: invalid magic\n");
		munmap(mapped, segment_size);
		return 1;
	}

	if(read_u32(mapped, 28) != 1) {
		fprintf(stderr, "rgbashm_stub: expected status ready\n");
		munmap(mapped, segment_size);
		return 1;
	}

	uint32_t data_size = read_u32(mapped, 24);
	uint8_t *pixels = mapped + RGBASHM_HEADER_SIZE;
	for(uint32_t i = 0; i < data_size; i++) {
		pixels[i]++;
	}

	mapped[28] = 0;
	mapped[29] = 0;
	mapped[30] = 0;
	mapped[31] = 2;

	munmap(mapped, segment_size);
	return 0;
}
