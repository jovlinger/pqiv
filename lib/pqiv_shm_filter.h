/**
 * pqiv rgbashm shared-memory filter transport
 *
 * Copyright (c) 2026, Phillip Berndt
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef PQIV_SHM_FILTER_H
#define PQIV_SHM_FILTER_H

#include <cairo.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib.h>
#include <stdint.h>

#define PQIV_RGBASHM_MAGIC "rgbashm"
#define PQIV_RGBASHM_HEADER_SIZE 32
#define PQIV_RGBASHM_PIXEL_OFFSET 32

typedef enum {
	PQIV_RGBASHM_STATUS_IDLE = 0,
	PQIV_RGBASHM_STATUS_READY = 1,
	PQIV_RGBASHM_STATUS_DONE_OK = 2,
	PQIV_RGBASHM_STATUS_ERROR = 3,
} pqiv_rgbashm_status_t;

typedef enum {
	PQIV_RGBASHM_PIXEL_RGB8 = 0,
	PQIV_RGBASHM_PIXEL_RGBA8 = 1,
} pqiv_rgbashm_pixel_format_t;

typedef struct {
	int fd;
	gchar *name;
	size_t segment_size;
	uint8_t *mapped;
	guint width;
	guint height;
	pqiv_rgbashm_pixel_format_t pixel_format;
} pqiv_shm_segment_t;

pqiv_shm_segment_t *pqiv_shm_create(guint width, guint height, pqiv_rgbashm_pixel_format_t pixel_format);

void pqiv_shm_destroy(pqiv_shm_segment_t *seg);

gboolean pqiv_surface_write_rgba8_to_shm(cairo_surface_t *surface, pqiv_shm_segment_t *seg);

void pqiv_shm_set_status(pqiv_shm_segment_t *seg, pqiv_rgbashm_status_t status);

pqiv_rgbashm_status_t pqiv_shm_get_status(const pqiv_shm_segment_t *seg);

gchar **pqiv_shm_build_child_environ(const pqiv_shm_segment_t *seg, const gchar *pipe_format_name);

/* Returns a pixbuf view into mapped shm; copy before pqiv_shm_destroy(). */
GdkPixbuf *pqiv_shm_to_pixbuf(const pqiv_shm_segment_t *seg);

#endif
