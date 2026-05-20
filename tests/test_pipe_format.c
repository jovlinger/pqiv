/**
 * Unit tests for lib/pqiv_pipe_format.c
 */

#include "../lib/pqiv_pipe_format.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

static void expect_true(gboolean value, const char *message) {
	if(!value) {
		fprintf(stderr, "FAIL: %s\n", message);
		failures++;
	}
}

static void expect_format(const gchar *command, pqiv_pipe_format_t format, const gchar *shell) {
	pqiv_pipe_parsed_t parsed;
	memset(&parsed, 0, sizeof(parsed));
	expect_true(pqiv_parse_pipe_command(command, &parsed), command);
	expect_true(parsed.format == format, command);
	expect_true(parsed.shell_command != NULL && strcmp(parsed.shell_command, shell) == 0, command);
	pqiv_pipe_parsed_clear(&parsed);
}

static void expect_invalid(const gchar *command) {
	pqiv_pipe_parsed_t parsed;
	memset(&parsed, 0, sizeof(parsed));
	expect_true(!pqiv_parse_pipe_command(command, &parsed), command);
	pqiv_pipe_parsed_clear(&parsed);
}

int main(void) {
	expect_format("|curves -brightness 10", PQIV_PIPE_FORMAT_PNG, "curves -brightness 10");
	expect_format("|.png curves -brightness 10", PQIV_PIPE_FORMAT_PNG, "curves -brightness 10");
	expect_format("|.shm curves -brightness 10", PQIV_PIPE_FORMAT_SHM, "curves -brightness 10");
	expect_format("|.pam curves", PQIV_PIPE_FORMAT_PAM, "curves");

	expect_invalid("|");
	expect_invalid("|.");
	expect_invalid("|.png");
	expect_invalid("|.pngcurves");
	expect_invalid("|.: cmd");
	expect_invalid("|.foo bar");

	if(failures != 0) {
		fprintf(stderr, "%d test_pipe_format failure(s)\n", failures);
		return 1;
	}
	printf("test_pipe_format: ok\n");
	return 0;
}
