/**
 * pqiv pipe command format parser
 *
 * Copyright (c) 2026, Phillip Berndt
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "pqiv_pipe_format.h"

#include <ctype.h>
#include <string.h>

static pqiv_pipe_format_t pqiv_pipe_format_from_name(const gchar *name, gsize len) {
	if(len == 3 && strncmp(name, "png", 3) == 0) {
		return PQIV_PIPE_FORMAT_PNG;
	}
	if(len == 3 && strncmp(name, "shm", 3) == 0) {
		return PQIV_PIPE_FORMAT_SHM;
	}
	if(len == 3 && strncmp(name, "pam", 3) == 0) {
		return PQIV_PIPE_FORMAT_PAM;
	}
	if(len == 3 && strncmp(name, "ppm", 3) == 0) {
		return PQIV_PIPE_FORMAT_PPM;
	}
	return PQIV_PIPE_FORMAT_UNKNOWN;
}

const gchar *pqiv_pipe_format_name(pqiv_pipe_format_t format) {
	switch(format) {
		case PQIV_PIPE_FORMAT_PNG:
			return "png";
		case PQIV_PIPE_FORMAT_SHM:
			return "shm";
		case PQIV_PIPE_FORMAT_PAM:
			return "pam";
		case PQIV_PIPE_FORMAT_PPM:
			return "ppm";
		default:
			return NULL;
	}
}

void pqiv_pipe_parsed_clear(pqiv_pipe_parsed_t *parsed) {
	if(parsed == NULL) {
		return;
	}
	g_free(parsed->shell_command);
	parsed->shell_command = NULL;
	parsed->format = PQIV_PIPE_FORMAT_UNKNOWN;
}

gboolean pqiv_parse_pipe_command(const gchar *external_filter, pqiv_pipe_parsed_t *out) {
	if(external_filter == NULL || external_filter[0] != '|' || out == NULL) {
		return FALSE;
	}

	pqiv_pipe_parsed_clear(out);

	if(external_filter[1] != '.') {
		if(external_filter[1] == '\0') {
			return FALSE;
		}
		out->format = PQIV_PIPE_FORMAT_PNG;
		out->shell_command = g_strdup(external_filter + 1);
		return out->shell_command != NULL;
	}

	const gchar *scan = external_filter + 2;
	if(*scan == '\0' || !g_ascii_isalnum(*scan)) {
		return FALSE;
	}

	const gchar *format_start = scan;
	while(*scan != '\0' && g_ascii_isalnum(*scan)) {
		scan++;
	}
	gsize format_len = (gsize)(scan - format_start);
	if(format_len == 0) {
		return FALSE;
	}

	pqiv_pipe_format_t format = pqiv_pipe_format_from_name(format_start, format_len);
	if(format == PQIV_PIPE_FORMAT_UNKNOWN) {
		return FALSE;
	}

	if(*scan == '\0') {
		return FALSE;
	}
	if(!g_ascii_isspace(*scan)) {
		return FALSE;
	}
	while(*scan != '\0' && g_ascii_isspace(*scan)) {
		scan++;
	}
	if(*scan == '\0') {
		return FALSE;
	}

	out->format = format;
	out->shell_command = g_strdup(scan);
	return out->shell_command != NULL;
}
