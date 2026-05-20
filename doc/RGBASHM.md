# rgbashm wire format

**Purpose:** A single POSIX shared-memory object holds a fixed header followed by
raw pixels. The parent (pqiv) writes the input image and sets `status=ready`;
the child maps the same object, may modify pixels **in place**, sets
`status=done_ok`, exits; the parent loads the result into its image tree.

**Prior art:** No standard to adopt. Magic describes content: **rgbashm** = RGB/RGBA
raster in shm.

## Magic (8 bytes)

| Offset | Bytes | Value |
|--------|-------|--------|
| 0-6 | ASCII | `rgbashm` |
| 7 | u8 | `0x00` |

Reject mapping if `memcmp(magic, "rgbashm\0", 8) != 0`.

## Header (version 1)

All multi-byte integers **little-endian**. Header size **32 bytes**; pixels begin
at offset 32.

| Offset | Size | Field | Value / meaning |
|--------|------|--------|-----------------|
| 0 | 8 | `magic` | `rgbashm\0` |
| 8 | 1 | `version` | `1` |
| 9 | 1 | `pixel_format` | `0` = RGB8, `1` = RGBA8 |
| 10 | 2 | `flags` | `0` reserved |
| 12 | 4 | `width` | pixels per row, > 0 |
| 16 | 4 | `height` | rows, > 0 |
| 20 | 4 | `stride` | bytes per row; v1 must equal `width * (3 or 4)` |
| 24 | 4 | `data_size` | must equal `stride * height` |
| 28 | 4 | `status` | lifecycle enum below |

### Pixel layout (offset 32+)

- Origin **top-left**, rows contiguous, **no row padding** beyond `stride` in v1.
- **RGB8:** `R,G,B` per pixel, 8 bits per channel, **sRGB** (same as typical
  GdkPixbuf load).
- **RGBA8:** `R,G,B,A` per pixel; **straight (non-premultiplied) alpha**;
  `A=255` opaque.
- This is **not** Cairo `CAIRO_FORMAT_ARGB32` (native endian, premultiplied,
  often BGRA in memory). pqiv **must convert** when writing shm and may convert
  when reading back for GdkPixbuf.

## Status enum (`status` field)

| Value | Name | Set by | Meaning |
|-------|------|--------|---------|
| 0 | idle | parent | Segment allocated; pixels undefined. |
| 1 | ready | parent | Input pixels valid; child may read and write. |
| 2 | done_ok | child | Filter finished successfully. |
| 3 | error | child | Filter failed; parent must discard result. |

### Synchronization contract (v1)

1. Parent creates segment, maps `MAP_SHARED`, fills pixels, sets `status=ready`
   (write pixels before status).
2. Parent spawns child with env (below); child maps same name `MAP_SHARED`.
3. Child runs only while `status==ready`; writes pixels; sets `status=done_ok`
   or `error`; `_exit(code)`.
4. Parent `waitpid`; applies result **only if** exit code 0 **and**
   `status==done_ok` and the user did not change the current image.
5. Parent unmaps and `shm_unlink`.

No mutex in v1: parent must not read pixels for display until child exits. Child
must not rely on parent reading partial results.

## Segment size

```text
segment_bytes = 32 + stride * height
stride = width * bytes_per_pixel
bytes_per_pixel = 3 (RGB8) or 4 (RGBA8)
```

Parent: `ftruncate(fd, segment_bytes)`. Child: verify `data_size` matches after map.

## POSIX object naming (not part of rgbashm bytes)

Recommended pattern: `/pqiv-filter-<pid>-<seq>` (leading `/` required on macOS
for `shm_open`). Mode `0600`. Unlink when done (success, failure, or user
navigates away).

## pqiv-to-child environment (invocation layer)

These are **not** in the shm header; they tell the filter how to attach:

| Variable | Example | Required for shm |
|----------|---------|------------------|
| `PQIV_PIPE_FORMAT` | `shm` | yes |
| `PQIV_SHM_NAME` | `/pqiv-filter-12345-1` | yes (argument to `shm_open`) |
| `PQIV_SHM_WIDTH` | `4160` | recommended |
| `PQIV_SHM_HEIGHT` | `3120` | recommended |
| `PQIV_SHM_PIXEL_FORMAT` | `1` (= RGBA8) | recommended |

Filters should prefer validating the **mapped header** over env alone.

## Why rgbashm instead of piping raw RGBA

| Approach | Pros | Cons |
|----------|------|------|
| Raw pipe `width+height+bytes` | Simple | Large memcpy; often slower than PNG on Unix pipe buffer |
| **rgbashm** | One copy into shm; child edits in place; no zlib | Requires pqiv + filter support; same-machine only |
