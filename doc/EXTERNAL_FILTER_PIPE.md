# External filter pipe commands

pqiv external **pipe** filters start with `|`. Transport is selected by an optional
**dot-suffix** before the shell command.

## Grammar

```text
pipe_command ::= "|" [ "." format WS ] shell_command

format       ::= "png" | "shm" | "pam" | "ppm" | ...   # lowercase, [a-z0-9]+ only
WS           ::= one or more ASCII whitespace
shell_command ::= passed verbatim to /bin/sh -c (as today)
```

## Rules

| Form | Meaning |
|------|---------|
| `\|curves ...` | **Legacy default:** same as `\|.png curves ...` (PNG on stdin/stdout) |
| `\|.png curves ...` | Explicit PNG pipe (documented default) |
| `\|.shm curves ...` | Shared-memory segment + env; in-place edit; no PNG on pipes |
| `\|.pam curves ...` | Netpbm PAM on stdin/stdout (debug/interop; unsupported in pqiv v1) |
| `\|.ppm curves ...` | Netpbm PPM on stdin/stdout (debug/interop; unsupported in pqiv v1) |

**Parser (pqiv):** if `external_filter[0]=='|'` and `external_filter[1]=='.'`, scan
`external_filter+2` for `[a-z0-9]+`, then skip `isspace()`; remainder (trimmed) is
`shell_command`. If `external_filter[1] != '.'`, format = `png`, command =
`external_filter+1`.

**Invalid (reject with error):** `|.`, `|.png` (no command after format),
`|.pngcurves` (no whitespace before command), `|.: cmd`, unknown format name.
Format names are normalized to lowercase.

## Environment

pqiv sets **`PQIV_PIPE_FORMAT`** to the format string (`png`, `shm`, ...) when
spawning so filters can branch without guessing.

For **shm**, see [RGBASHM.md](RGBASHM.md) for segment layout and additional
`PQIV_SHM_*` variables.

## Wire format registry

| Format | Transport |
|--------|-----------|
| **png** (default) | PNG bytes on stdin and stdout. `\|cmd` == `\|.png cmd`. |
| **shm** | POSIX shared memory, layout **rgbashm** ([RGBASHM.md](RGBASHM.md)) |
| **pam** | Netpbm PAM on stdin/stdout (v1: pqiv reports unsupported) |
| **ppm** | Netpbm PPM on stdin/stdout (v1: pqiv reports unsupported) |

## Profiling

Set `PQIV_FILTER_PROFILE=1` to print per-filter timing on stderr (milliseconds):

```bash
PQIV_FILTER_PROFILE=1 pqiv --command-1 '|.shm curves -brightness 10' image.jpg
```

Phases: surface prepare, pqiv export to shm (or parallel PNG encode on the png path),
child wait (shell + filter), pqiv import, optional PNG re-encode on the shm path,
and tree insert. Decode and redraw are asynchronous after insert.

## pqivrc examples

```text
pqiv --command-1 '|.png curves -brightness 10'
pqiv --command-2 '|.shm curves -brightness 10'
pqiv --command-3 '|curves -brightness 10'
```
