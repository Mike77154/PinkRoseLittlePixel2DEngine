# Changelog

## v1.1.0

### Added

- `replay_buffer` and `replay_buffer_size` in `c89jpeg_encode_source_resume_params`
- `c89jpeg_encoder_resume_replay_buffer_size()`
- replay-backed table preparation for `C89JPEG_HUFFMAN_OPTIMAL` on the source-resume path
- replay-backed validation for `C89JPEG_HUFFMAN_CUSTOM` on the source-resume path
- `tests/test_c89jpeg.c`
- `Makefile`

### Changed

- `c89jpeg_encoder_resume_begin_source()` now accepts default, optimal, and custom Huffman modes
- the streamed source-resume state can emit prefix output before the replay image is fully available, then suspend at the table boundary and continue once replay-backed statistics are ready
- `examples/example_source_resume_encode.c` now demonstrates optimal Huffman with the replay layer

### Notes

- the replay layer is still caller-owned memory; the library continues to avoid heap allocation
- abbreviated/shared-table source-resume sessions continue to use the existing single-pass shared-table flow
