# c89jpeg v1.1.0

Baseline/JFIF JPEG library in C89 with these project rules:

- no `malloc/calloc/realloc` inside the library
- fixed-point DCT/IDCT path
- baseline Huffman JPEG only
- source/sink, ROI, abbreviated-stream, and resumable decode paths
- resumable encoder output
- shared tables-only and abbreviated-image workflows
- source-input encode from a row callback
- fully resumable source-input encode state that combines partial row ingestion and partial output emission
- **new in v1.1.0:** optional caller-owned replay layer for `C89JPEG_HUFFMAN_OPTIMAL` and `C89JPEG_HUFFMAN_CUSTOM` on the source-resume path

## New in v1.1.0

### 1. Optional replay layer for streamed source-resume encode

`c89jpeg_encode_source_resume_params` now accepts:

- `replay_buffer`
- `replay_buffer_size`

and the library now exposes:

- `c89jpeg_encoder_resume_replay_buffer_size()`

This enables the streamed source-resume state to capture rows once into caller-owned memory, compute per-image Huffman statistics from that captured image, and then continue the same resumable state into entropy coding.

### 2. `C89JPEG_HUFFMAN_OPTIMAL` works on the source-resume path

With a replay buffer present, the source-resume encoder can:

1. emit prefix segments (`SOI`, optional `APP0`, `DQT`, `SOF0`)
2. suspend while waiting for enough rows to build the final tables
3. derive optimal Huffman tables from the replayed image
4. resume and emit `DHT`, `SOS`, and scan data incrementally

### 3. `C89JPEG_HUFFMAN_CUSTOM` also works with the replay layer

The same replay path is used to validate symbol coverage for custom tables before the resumable scan begins.

## Build

```sh
make clean
make all
make test
make examples
```

Artifacts are written into `build/`.

## Examples

- `examples/example_source_resume_encode.c`
  - streamed source-resume encode with **optimal Huffman + replay**
  - writes `build/example_source_resume_optimal_replay.jpg`
  - writes `build/example_source_resume_optimal_replay.ppm`

- `examples/example_source_resume_session.c`
  - trained shared-table session + resumable source input
  - writes `build/example_source_resume_tables.jpg`
  - writes `build/example_source_resume_frame1.abbr.jpg`
  - writes `build/example_source_resume_frame1.ppm`

## Typical replay-enabled streamed-resume usage

```c
c89jpeg_encoder enc;
c89jpeg_encoder_resume resume;
c89jpeg_encode_source_resume_params srp;

memset(&srp, 0, sizeof(srp));
srp.width = width;
srp.height = height;
srp.stride_bytes = stride_bytes;
srp.pixel_format = C89JPEG_PIXFMT_RGB24;
srp.subsampling = C89JPEG_SUBSAMP_420;
srp.quality = 84;
srp.restart_interval = 6;
srp.emit_jfif = 1;
srp.huffman_mode = C89JPEG_HUFFMAN_OPTIMAL;
srp.row_window = row_window;
srp.row_window_size = c89jpeg_encoder_source_row_cache_size(
    width, C89JPEG_PIXFMT_RGB24, C89JPEG_SUBSAMP_420, stride_bytes);
srp.replay_buffer = replay_window;
srp.replay_buffer_size = c89jpeg_encoder_resume_replay_buffer_size(
    width, height, stride_bytes);
srp.staging_buffer = out_window;
srp.staging_capacity = out_window_size;
srp.emit_chunk_size = 211;

c89jpeg_encoder_init(&enc);
c89jpeg_encoder_resume_begin_source(&resume, &enc, &srp);

while (!c89jpeg_encoder_resume_is_finished(&resume)) {
    if (c89jpeg_encoder_resume_needs_input(&resume)) {
        c89jpeg_u32 need = c89jpeg_encoder_resume_source_rows_needed(&resume);
        c89jpeg_u32 accepted = 0;
        c89jpeg_encoder_resume_feed_rows(&resume, rows, need, stride_bytes, &accepted);
        if (all_rows_have_been_fed) c89jpeg_encoder_resume_finish_input(&resume);
    }

    for (;;) {
        c89jpeg_u32 out_chunk = 0;
        c89jpeg_status st = c89jpeg_encoder_resume_pull(&resume, out_buf, out_cap, &out_chunk);
        if (st == C89JPEG_OK || out_chunk == 0) break;
    }
}
```

## Validation highlights

- optimal source-resume + replay matches `c89jpeg_encode_source_memory()` **byte-for-byte**
- the encoder can emit a non-zero prefix before all rows arrive
- missing replay storage for optimal mode fails early with `short buffer`
- custom Huffman replay also works in the streamed-resume path
- shared-table resumable source sessions still work unchanged

## Current project scope

Still intentionally limited to baseline sequential Huffman JPEG:

- `SOF0`
- 8-bit samples
- grayscale and RGB input
- `4:4:4`, `4:2:2`, `4:2:0`
- fixed-point transform path
- no heap allocation inside the library

Not implemented:

- progressive JPEG
- arithmetic coding
- lossless JPEG
- coefficient-domain transcode path
