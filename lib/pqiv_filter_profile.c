/**
 * Optional wall-clock profiling for external pipe filters.
 */

#include "pqiv_filter_profile.h"

#include <stdio.h>
#include <string.h>

static gboolean pqiv_filter_profile_enabled(void) {
	const gchar *value = g_getenv("PQIV_FILTER_PROFILE");
	return value != NULL && value[0] != '\0' && strcmp(value, "0") != 0;
}

void pqiv_filter_profile_begin(pqiv_filter_profile_t *profile, const gchar *transport, const gchar *shell_command) {
	memset(profile, 0, sizeof(*profile));
	profile->transport = transport;
	profile->shell_command = shell_command;
	profile->enabled = pqiv_filter_profile_enabled();
	if(!profile->enabled) {
		return;
	}
	profile->start_us = g_get_monotonic_time();
	profile->mark_us = profile->start_us;
}

void pqiv_filter_profile_mark(pqiv_filter_profile_t *profile, gint64 *phase_us) {
	if(!profile->enabled) {
		return;
	}
	gint64 now = g_get_monotonic_time();
	*phase_us = now - profile->mark_us;
	profile->mark_us = now;
}

void pqiv_filter_profile_finish(pqiv_filter_profile_t *profile) {
	if(!profile->enabled) {
		return;
	}
	profile->total_us = g_get_monotonic_time() - profile->start_us;

	gdouble ms = 1000.0;
	const gchar *png_note = "";
	if(profile->transport != NULL && strcmp(profile->transport, "png") == 0) {
		png_note = "  note: png path runs cairo->PNG encode on a writer thread in parallel with child_wait.\n";
	}
	fprintf(stderr,
		"pqiv filter profile [%s] `%s'\n"
		"  prepare_surface     %7.2f ms  (scaled cairo surface for filter)\n"
		"  pqiv_export         %7.2f ms  (cairo->shm or PNG bytes to child stdin)\n"
		"  child_wait          %7.2f ms  (/bin/sh + filter; includes curves)\n"
		"  pqiv_import         %7.2f ms  (shm->pixbuf copy or read filter stdout)\n"
		"  pqiv_install_result %7.2f ms  (shm: pixbuf->cairo; png path: re-encode to PNG)\n"
		"  insert_tree         %7.2f ms  (add FILTER_OUTPUT; decode/render async)\n"
		"  total (this thread) %7.2f ms\n"
		"%s"
		"  note: GdkPixbuf decode + window redraw run on the image-loader / main thread after insert.\n"
		"  note: set CURVES_PROFILE=1 on curves for child-side phase split (if supported).\n",
		profile->transport ? profile->transport : "?",
		profile->shell_command ? profile->shell_command : "",
		profile->prepare_us / ms,
		profile->export_us / ms,
		profile->child_wait_us / ms,
		profile->import_us / ms,
		profile->encode_us / ms,
		profile->insert_us / ms,
		profile->total_us / ms,
		png_note);
}
