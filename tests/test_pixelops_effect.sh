#!/bin/sh
set -eu

PQIV=${PQIV:-./pqiv}

images="
$HOME/historypix/Trash/2c2eac0d-9dd0-4bcf-a004-156879978faa.JPG
$HOME/historypix/Trash/60065410549__1BF44B84-D0E6-4438-98B0-4CF756FFF6.JPG
"

actions="
adjust_brightness(10)
adjust_brightness(-10)
adjust_contrast(10)
adjust_contrast(-10)
adjust_gamma(10)
adjust_gamma(-10)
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

	for action in $actions; do
		output=$(
			printf '%s\n' \
				'set_status_output(1)' \
				"$action" \
				'set_status_output(1)' \
				'quit()' |
				PQIVRC_PATH="$tmp_config" "$PQIV" --actions-from-stdin "$image"
		)

		printf '%s\n' "$output" |
			awk -v image="$image" -v action="$action" '
				/^CURRENT_FILE_PIXELS_HASH=/ {
					hash = substr($0, index($0, "=") + 1)
					count++
					if (count == 1) {
						before = hash
					}
					else if (count == 2) {
						after = hash
					}
				}
				END {
					if (count < 2) {
						printf "%s %s produced only %d hash samples\n", image, action, count > "/dev/stderr"
						exit 1
					}
					if (before == after) {
						printf "%s %s did not change pixels (hash %s)\n", image, action, before > "/dev/stderr"
						exit 1
					}
				}
			'
	done
done

echo "test_pixelops_effect: ok"
