#!/bin/sh
set -eu

PQIV=${PQIV:-./pqiv}

images="
$HOME/historypix/Trash/2c2eac0d-9dd0-4bcf-a004-156879978faa.JPG
$HOME/historypix/Trash/60065410549__1BF44B84-D0E6-4438-98B0-4CF756FFF6.JPG
"

tmp_config=$(mktemp "${TMPDIR:-/tmp}/pqiv-pixelops-rc.XXXXXX")
trap 'rm -f "$tmp_config"' EXIT

cat >"$tmp_config" <<'EOF'
[options]
fullscreen=1
scale-images-up=1
EOF

for image in $images; do
	if ! [ -f "$image" ]; then
		echo "missing test image: $image" >&2
		exit 1
	fi

	output=$(
		printf '%s\n' \
			'set_status_output(1)' \
			'adjust_brightness(10)' \
			'set_status_output(1)' \
			'adjust_contrast(10)' \
			'set_status_output(1)' \
			'adjust_gamma(10)' \
			'set_status_output(1)' \
			'quit()' |
			PQIVRC_PATH="$tmp_config" "$PQIV" --actions-from-stdin "$image"
	)

	printf '%s\n' "$output" |
	awk -v image="$image" '
		/^CURRENT_FILE_WIDTH=/ { width = substr($0, index($0, "=") + 1) }
		/^CURRENT_FILE_HEIGHT=/ {
			height = substr($0, index($0, "=") + 1)
			if (first_width == "") {
				first_width = width
				first_height = height
			}
			count++
			if (width != first_width || height != first_height) {
				printf "%s changed dimensions: got %sx%s, expected %sx%s\n", image, width, height, first_width, first_height > "/dev/stderr"
				exit 1
			}
		}
		END {
			if (count < 4) {
				printf "%s produced only %d dimension samples\n", image, count > "/dev/stderr"
				exit 1
			}
		}
	'
done

echo "test_pixelops_dimensions: ok"
