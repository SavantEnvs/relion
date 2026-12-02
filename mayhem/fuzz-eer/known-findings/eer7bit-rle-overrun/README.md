# EER 7-bit RLE decoder writes past `positions`

`crash.eer` (first byte = upsampling selector, rest = EER/TIFF file) is a 2048x2048 EER7bit
movie whose RLE stream does not cover all `total_pixels` within its strip. The 7+4-bit loop in
`EERRenderer::renderFrames` (src/renderEER.cpp, the `rle_bits == 7 && subpixel_bits == 4` branch)
has no bound on the read position against `frame_sizes[iframe]` and none on `n_electron` against
`positions.size()` (= `frame_sizes * 2`), so it keeps decoding past the frame and writes
`positions[n_electron]` out of bounds: ASan heap-buffer-overflow WRITE at renderEER.cpp:460.
The 8-bit branch got a `pos_limit` check in upstream fix bfaeff3896; the 7-bit branch did not.

Reproduce: `/mayhem/fuzz_eer-standalone crash.eer` (or `/mayhem/fuzz_eer crash.eer`).
It is kept out of `testsuite/` because a crashing seed fails Mayhem's regression-testing smoke test.
