/**
 * Unit tests for lib/pqiv_shm_filter.c (segment lifecycle and header)
 */

#include "../lib/pqiv_shm_filter.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

static void expect_true(gboolean value, const char *message) {
	if(!value) {
		fprintf(stderr, "FAIL: %s\n", message);
		failures++;
	}
}

int main(void) {
	pqiv_shm_segment_t *seg = pqiv_shm_create(2, 2, PQIV_RGBASHM_PIXEL_RGBA8);
	expect_true(seg != NULL, "pqiv_shm_create");
	if(seg == NULL) {
		return 1;
	}

	expect_true(seg->width == 2 && seg->height == 2, "dimensions");
	expect_true(memcmp(seg->mapped, PQIV_RGBASHM_MAGIC, 8) == 0, "magic");
	expect_true(seg->mapped[8] == 1, "version");
	expect_true(seg->mapped[9] == PQIV_RGBASHM_PIXEL_RGBA8, "pixel_format");
	expect_true(pqiv_shm_get_status(seg) == PQIV_RGBASHM_STATUS_IDLE, "initial status");

	pqiv_shm_set_status(seg, PQIV_RGBASHM_STATUS_READY);
	expect_true(pqiv_shm_get_status(seg) == PQIV_RGBASHM_STATUS_READY, "ready status");

	uint8_t *pixels = seg->mapped + PQIV_RGBASHM_PIXEL_OFFSET;
	pixels[0] = 10;
	pixels[1] = 20;
	pixels[2] = 30;
	pixels[3] = 255;

	pqiv_shm_set_status(seg, PQIV_RGBASHM_STATUS_DONE_OK);
	expect_true(pqiv_shm_get_status(seg) == PQIV_RGBASHM_STATUS_DONE_OK, "done_ok status");

	GdkPixbuf *pixbuf = pqiv_shm_to_pixbuf(seg);
	expect_true(pixbuf != NULL, "pqiv_shm_to_pixbuf");
	if(pixbuf != NULL) {
		GdkPixbuf *pixbuf_copy = gdk_pixbuf_copy(pixbuf);
		g_object_unref(pixbuf);
		pqiv_shm_destroy(seg);
		seg = NULL;
		expect_true(pixbuf_copy != NULL, "gdk_pixbuf_copy before shm destroy");
		if(pixbuf_copy != NULL) {
			expect_true(gdk_pixbuf_get_width(pixbuf_copy) == 2, "pixbuf width");
			expect_true(gdk_pixbuf_get_pixels(pixbuf_copy)[0] == 10, "pixbuf pixel after destroy");
			g_object_unref(pixbuf_copy);
		}
	}

	if(seg != NULL) {
		pqiv_shm_destroy(seg);
	}

	if(failures != 0) {
		fprintf(stderr, "%d test_rgbashm failure(s)\n", failures);
		return 1;
	}
	printf("test_rgbashm: ok\n");
	return 0;
}
