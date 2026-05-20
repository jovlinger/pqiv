/**
 * pqiv rgbashm shared-memory filter transport
 *
 * Copyright (c) 2026, Phillip Berndt
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "pqiv_shm_filter.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static guint pqiv_shm_sequence = 0;

static void pqiv_rgbashm_write_u32(uint8_t *base, size_t offset, uint32_t value) {
	base[offset] = (uint8_t)(value & 0xff);
	base[offset + 1] = (uint8_t)((value >> 8) & 0xff);
	base[offset + 2] = (uint8_t)((value >> 16) & 0xff);
	base[offset + 3] = (uint8_t)((value >> 24) & 0xff);
}

static uint32_t pqiv_rgbashm_read_u32(const uint8_t *base, size_t offset) {
	return (uint32_t)base[offset]
		| ((uint32_t)base[offset + 1] << 8)
		| ((uint32_t)base[offset + 2] << 16)
		| ((uint32_t)base[offset + 3] << 24);
}

static guint pqiv_rgbashm_bytes_per_pixel(pqiv_rgbashm_pixel_format_t pixel_format) {
	return pixel_format == PQIV_RGBASHM_PIXEL_RGB8 ? 3 : 4;
}

static void pqiv_shm_init_header(pqiv_shm_segment_t *seg) {
	uint8_t *header = seg->mapped;
	memcpy(header, PQIV_RGBASHM_MAGIC, 8);
	header[8] = 1;
	header[9] = (uint8_t)seg->pixel_format;
	header[10] = 0;
	header[11] = 0;
	guint bpp = pqiv_rgbashm_bytes_per_pixel(seg->pixel_format);
	guint stride = seg->width * bpp;
	guint data_size = stride * seg->height;
	pqiv_rgbashm_write_u32(header, 12, seg->width);
	pqiv_rgbashm_write_u32(header, 16, seg->height);
	pqiv_rgbashm_write_u32(header, 20, stride);
	pqiv_rgbashm_write_u32(header, 24, data_size);
	pqiv_rgbashm_write_u32(header, 28, PQIV_RGBASHM_STATUS_IDLE);
}

pqiv_shm_segment_t *pqiv_shm_create(guint width, guint height, pqiv_rgbashm_pixel_format_t pixel_format) {
	if(width == 0 || height == 0) {
		return NULL;
	}

	pqiv_shm_segment_t *seg = g_slice_new0(pqiv_shm_segment_t);
	seg->width = width;
	seg->height = height;
	seg->pixel_format = pixel_format;
	seg->fd = -1;

	guint bpp = pqiv_rgbashm_bytes_per_pixel(pixel_format);
	seg->segment_size = PQIV_RGBASHM_PIXEL_OFFSET + (size_t)width * bpp * height;

	pqiv_shm_sequence++;
	seg->name = g_strdup_printf("/pqiv-filter-%d-%u", (int)getpid(), pqiv_shm_sequence);

	seg->fd = shm_open(seg->name, O_CREAT | O_RDWR, 0600);
	if(seg->fd < 0) {
		pqiv_shm_destroy(seg);
		return NULL;
	}

	if(ftruncate(seg->fd, (off_t)seg->segment_size) != 0) {
		pqiv_shm_destroy(seg);
		return NULL;
	}

	seg->mapped = mmap(NULL, seg->segment_size, PROT_READ | PROT_WRITE, MAP_SHARED, seg->fd, 0);
	if(seg->mapped == MAP_FAILED) {
		seg->mapped = NULL;
		pqiv_shm_destroy(seg);
		return NULL;
	}

	pqiv_shm_init_header(seg);
	return seg;
}

void pqiv_shm_destroy(pqiv_shm_segment_t *seg) {
	if(seg == NULL) {
		return;
	}
	if(seg->mapped != NULL && seg->mapped != MAP_FAILED) {
		munmap(seg->mapped, seg->segment_size);
	}
	if(seg->fd >= 0) {
		close(seg->fd);
	}
	if(seg->name != NULL) {
		shm_unlink(seg->name);
		g_free(seg->name);
	}
	g_slice_free(pqiv_shm_segment_t, seg);
}

void pqiv_shm_set_status(pqiv_shm_segment_t *seg, pqiv_rgbashm_status_t status) {
	if(seg == NULL || seg->mapped == NULL) {
		return;
	}
	pqiv_rgbashm_write_u32(seg->mapped, 28, (uint32_t)status);
}

pqiv_rgbashm_status_t pqiv_shm_get_status(const pqiv_shm_segment_t *seg) {
	if(seg == NULL || seg->mapped == NULL) {
		return PQIV_RGBASHM_STATUS_ERROR;
	}
	return (pqiv_rgbashm_status_t)pqiv_rgbashm_read_u32(seg->mapped, 28);
}

static uint8_t pqiv_unpremultiply_channel(uint8_t channel, uint8_t alpha) {
	if(alpha == 0) {
		return 0;
	}
	if(alpha == 255) {
		return channel;
	}
	return (uint8_t)(((unsigned)channel * 255u + (unsigned)alpha / 2u) / (unsigned)alpha);
}

gboolean pqiv_surface_write_rgba8_to_shm(cairo_surface_t *surface, pqiv_shm_segment_t *seg) {
	if(surface == NULL || seg == NULL || seg->mapped == NULL) {
		return FALSE;
	}
	if(cairo_surface_get_type(surface) != CAIRO_SURFACE_TYPE_IMAGE) {
		return FALSE;
	}
	if(cairo_image_surface_get_format(surface) != CAIRO_FORMAT_ARGB32) {
		return FALSE;
	}

	cairo_surface_flush(surface);
	gint surface_width = cairo_image_surface_get_width(surface);
	gint surface_height = cairo_image_surface_get_height(surface);
	if((guint)surface_width != seg->width || (guint)surface_height != seg->height) {
		return FALSE;
	}

	gint stride = cairo_image_surface_get_stride(surface);
	const uint8_t *src = cairo_image_surface_get_data(surface);
	uint8_t *dst = seg->mapped + PQIV_RGBASHM_PIXEL_OFFSET;
	guint dst_stride = seg->width * 4;

	for(guint y = 0; y < seg->height; y++) {
		const uint8_t *src_row = src + (size_t)y * (size_t)stride;
		uint8_t *dst_row = dst + (size_t)y * (size_t)dst_stride;
		for(guint x = 0; x < seg->width; x++) {
			const uint8_t *p = src_row + x * 4;
			uint8_t b = p[0];
			uint8_t g = p[1];
			uint8_t r = p[2];
			uint8_t a = p[3];
			r = pqiv_unpremultiply_channel(r, a);
			g = pqiv_unpremultiply_channel(g, a);
			b = pqiv_unpremultiply_channel(b, a);
			dst_row[x * 4 + 0] = r;
			dst_row[x * 4 + 1] = g;
			dst_row[x * 4 + 2] = b;
			dst_row[x * 4 + 3] = a;
		}
	}

	return TRUE;
}

gchar **pqiv_shm_build_child_environ(const pqiv_shm_segment_t *seg, const gchar *pipe_format_name) {
	gchar **env = g_get_environ();
	env = g_environ_setenv(env, "PQIV_PIPE_FORMAT", pipe_format_name, TRUE);
	env = g_environ_setenv(env, "PQIV_SHM_NAME", seg->name, TRUE);
	gchar *width_str = g_strdup_printf("%u", seg->width);
	gchar *height_str = g_strdup_printf("%u", seg->height);
	gchar *pixel_format_str = g_strdup_printf("%u", (unsigned)seg->pixel_format);
	env = g_environ_setenv(env, "PQIV_SHM_WIDTH", width_str, TRUE);
	env = g_environ_setenv(env, "PQIV_SHM_HEIGHT", height_str, TRUE);
	env = g_environ_setenv(env, "PQIV_SHM_PIXEL_FORMAT", pixel_format_str, TRUE);
	g_free(width_str);
	g_free(height_str);
	g_free(pixel_format_str);
	return env;
}

GdkPixbuf *pqiv_shm_to_pixbuf(const pqiv_shm_segment_t *seg) {
	if(seg == NULL || seg->mapped == NULL) {
		return NULL;
	}
	if(seg->pixel_format != PQIV_RGBASHM_PIXEL_RGBA8) {
		return NULL;
	}
	if(memcmp(seg->mapped, PQIV_RGBASHM_MAGIC, 8) != 0) {
		return NULL;
	}

	guint stride = seg->width * 4;
	const guchar *pixels = seg->mapped + PQIV_RGBASHM_PIXEL_OFFSET;
	return gdk_pixbuf_new_from_data(
		pixels,
		GDK_COLORSPACE_RGB,
		TRUE,
		8,
		(int)seg->width,
		(int)seg->height,
		(int)stride,
		NULL,
		NULL);
}
