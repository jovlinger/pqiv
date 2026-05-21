#!/bin/sh
set -eu

PQIV=${PQIV:-./pqiv}

images="
$HOME/historypix/Trash/2c2eac0d-9dd0-4bcf-a004-156879978faa.JPG
$HOME/historypix/Trash/60065410549__1BF44B84-D0E6-4438-98B0-4CF756FFF6.JPG
"

keys="b B c C g G"

tmp_config=$(mktemp "${TMPDIR:-/tmp}/pqiv-pixelops-rc.XXXXXX")
trap 'rm -f "$tmp_config"' EXIT

cat >"$tmp_config" <<'EOF'
[options]
fullscreen=1
scale-images-up=1

[keybindings]
b { adjust_brightness(10) }
B { adjust_brightness(-10) }
c { adjust_contrast(10) }
C { adjust_contrast(-10) }
g { adjust_gamma(10) }
G { adjust_gamma(-10) }
EOF

for image in $images; do
	if ! [ -f "$image" ]; then
		echo "missing test image: $image" >&2
		exit 1
	fi

	for key in $keys; do
		output=$(
			{
				printf '%s\n' 'set_status_output(1)' "send_keys($key)"
				sleep 1
				printf '%s\n' 'set_status_output(1)' 'quit()'
			} | PQIVRC_PATH="$tmp_config" "$PQIV" --actions-from-stdin "$image"
		)

		printf '%s\n' "$output" |
			awk -v image="$image" -v key="$key" '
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
				/^CURRENT_FILE_DISPLAY_PIXELS_HASH=/ {
					hash = substr($0, index($0, "=") + 1)
					display_count++
					if (display_count == 1) {
						display_before = hash
					}
					else if (display_count == 2) {
						display_after = hash
					}
				}
				END {
					if (count < 2) {
						printf "%s key %s produced only %d hash samples\n", image, key, count > "/dev/stderr"
						exit 1
					}
					if (before == after) {
						printf "%s key %s did not change pixels (hash %s)\n", image, key, before > "/dev/stderr"
						exit 1
					}
					if (display_count < 2) {
						printf "%s key %s produced only %d display hash samples\n", image, key, display_count > "/dev/stderr"
						exit 1
					}
					if (display_before == display_after) {
						printf "%s key %s did not change displayed pixels (hash %s)\n", image, key, display_before > "/dev/stderr"
						exit 1
					}
				}
			'
	done
done

echo "test_pixelops_keybindings: ok"
