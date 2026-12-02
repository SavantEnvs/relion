// EER electron-event movies (renderEER.cpp): EERRenderer::read (TIFF container / legacy) then
// renderFrames over every frame, as relion_motion_correction and relion_convert_to_tiff do.
// First input byte picks the upsampling factor (1, 2 or 3 — the values relion accepts).
#include "fuzz_common.h"
#include "src/renderEER.h"

// Inputs the harness declines (each is a known upstream defect or an out-of-memory, not new code):
//  * legacy (non-TIFF) container whose footer walk steps before the start of the file.
//    EERRenderer::readLegacy walks back from the end, 24-byte footer then 8-byte frame size,
//    without checking that pos is still >= 0 (src/renderEER.cpp:267-273): every legacy file
//    shorter than 24 bytes, i.e. nearly every mutated input, reads before the heap buffer
//    (ASan heap-buffer-overflow in strncmp, readLegacy renderEER.cpp:270). That defect is
//    recorded by Mayhem (fuzz-eer runs #1/#3); declining it keeps the target from stopping on
//    it at every start, so it still reaches renderFrames and the TIFF path.
//  * legacy container with a frame-size field > 16 MiB: renderFrames sizes its electron buffers
//    from that unchecked 64-bit field (frame_size * 2 elements), so a few bytes ask for gigabytes
//    and every such input is an out-of-memory, not a memory-safety finding. Sizes up to 16 MiB
//    still go through, so a bogus size that pushes a frame start before the buffer still reaches
//    renderFrames.
//  * TIFF container whose raw strips overrun the file: lazyReadFrames REPORT_ERRORs inside an
//    `omp critical` block, which cannot propagate and becomes std::terminate on every such input.
//    The walk below is the same check it makes (same int truncation), done beforehand. It also
//    declines a directory libtiff cannot load: lazyReadFrames ignores TIFFSetDirectory's result
//    and reads a stale strip table.
static bool eer_legacy_ok(const uint8_t *d, size_t n)
{
	// the same walk as readLegacy (renderEER.cpp:266-285)
	long long pos = (long long)n;
	while (pos > 0)
	{
		pos -= 24;
		if (pos < 0) return false;
		if (memcmp("ThermoFisherECComprOK000", d + pos, 24) != 0) return true; // read() rejects it
		pos -= 8;
		if (pos < 0) return false;
		long long words;
		memcpy(&words, d + pos, 8);
		if (words < 0 || words > (16LL << 20) / 8) return false;
		pos -= words * 8;
	}
	return true;
}

static bool eer_tiff_ok(TIFF *t, long long file_size)
{
	long long pos = 0;
	int nframes = TIFFNumberOfDirectories(t);
	for (int frame = 0; frame < nframes; frame++)
	{
		// A directory libtiff fails to load leaves its strip table stale: TIFFRawStripSize then
		// returns garbage, which renderFrames would take as the frame size (an OOM).
		if (!TIFFSetDirectory(t, frame)) return false;
		const int nstrips = TIFFNumberOfStrips(t);
		for (int strip = 0; strip < nstrips; strip++)
		{
			const int strip_size = TIFFRawStripSize(t, strip);
			if (strip_size < 0 || pos + strip_size >= file_size) return false;
			pos += strip_size;
		}
	}
	return true;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1) return -1;
	int ups = 1 + data[0] % 3;
	std::string fn = fuzz_fresh_dir() + "/input.eer";
	fuzz_write_file(fn, data + 1, size - 1);
	// read() takes the legacy path exactly when libtiff cannot open the file (renderEER.cpp:172-178).
	EERRenderer::silenceTIFFWarnings();
	TIFF *t = TIFFOpen(fn.c_str(), "r");
	if (t == nullptr && !eer_legacy_ok(data + 1, size - 1)) return -1;
	if (t != nullptr) TIFFClose(t);
	try
	{
		EERRenderer r;
		r.read(fn, ups);
		int n = r.getNFrames();
		if (n <= 0) return 0;
		// An EER frame renders to a getHeight() x getWidth() image (4096^2 << upsampling on real
		// detectors); bound it like a real 8K super-resolution frame.
		if ((long long)r.getWidth() * r.getHeight() > (1LL << 26)) return -1;
		if (t != nullptr)
		{
			TIFF *t2 = TIFFOpen(fn.c_str(), "r");
			bool ok = t2 != nullptr && eer_tiff_ok(t2, (long long)size - 1);
			if (t2) TIFFClose(t2);
			if (!ok) return -1;
		}
		MultidimArray<float> out;
		r.renderFrames(1, n, out);
	}
	FUZZ_CATCH_ALL
	return 0;
}
