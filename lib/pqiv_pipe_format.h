/**
 * pqiv pipe command format parser
 *
 * Copyright (c) 2026, Phillip Berndt
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef PQIV_PIPE_FORMAT_H
#define PQIV_PIPE_FORMAT_H

#include <glib.h>

typedef enum {
	PQIV_PIPE_FORMAT_UNKNOWN = -1,
	PQIV_PIPE_FORMAT_PNG = 0,
	PQIV_PIPE_FORMAT_SHM,
	PQIV_PIPE_FORMAT_PAM,
	PQIV_PIPE_FORMAT_PPM,
} pqiv_pipe_format_t;

typedef struct {
	pqiv_pipe_format_t format;
	gchar *shell_command;
} pqiv_pipe_parsed_t;

const gchar *pqiv_pipe_format_name(pqiv_pipe_format_t format);

gboolean pqiv_parse_pipe_command(const gchar *external_filter, pqiv_pipe_parsed_t *out);

void pqiv_pipe_parsed_clear(pqiv_pipe_parsed_t *parsed);

#endif
