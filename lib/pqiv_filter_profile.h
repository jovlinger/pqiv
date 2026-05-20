/**
 * Optional wall-clock profiling for external pipe filters.
 *
 * Enable with: PQIV_FILTER_PROFILE=1 pqiv ...
 */

#ifndef PQIV_FILTER_PROFILE_H
#define PQIV_FILTER_PROFILE_H

#include <glib.h>

typedef struct {
	gboolean enabled;
	const gchar *transport;
	const gchar *shell_command;
	gint64 start_us;
	gint64 mark_us;
	gint64 prepare_us;
	gint64 export_us;
	gint64 child_wait_us;
	gint64 import_us;
	gint64 encode_us;
	gint64 insert_us;
	gint64 total_us;
} pqiv_filter_profile_t;

void pqiv_filter_profile_begin(pqiv_filter_profile_t *profile, const gchar *transport, const gchar *shell_command);

void pqiv_filter_profile_mark(pqiv_filter_profile_t *profile, gint64 *phase_us);

void pqiv_filter_profile_finish(pqiv_filter_profile_t *profile);

#endif
