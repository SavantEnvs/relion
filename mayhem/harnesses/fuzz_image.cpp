// relion image readers through the public Image<RFLOAT>::read(filename) entry point. The file
// extension selects the reader (image.h _read): FUZZ_IMG_EXT is set per target at build time
// (.mrcs -> rwMRC.h, .spi -> rwSPIDER.h, .tif -> rwTIFF.h via TIFFOpen, the path relion
// programs read TIFF movies through).
#include "fuzz_common.h"
#include "src/image.h"

#ifndef FUZZ_IMG_EXT
#error "define FUZZ_IMG_EXT"
#endif

// relion loads whole maps/stacks into RAM; header dimensions beyond this would only measure the
// host's memory, so such inputs are rejected after the header-only read.
static const unsigned long long kMaxVoxels = 1ULL << 24;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	std::string fn = fuzz_fresh_dir() + "/input" FUZZ_IMG_EXT;
	fuzz_write_file(fn, data, size);
	try
	{
		Image<RFLOAT> hdr;
		hdr.read(fn, false);
		int x, y, z; long int n;
		hdr.getDimensions(x, y, z, n);
		if (x <= 0 || y <= 0 || z <= 0 || n <= 0) return -1;
		unsigned long long v = (unsigned long long)x * y;
		if (v > kMaxVoxels || (v *= z) > kMaxVoxels || (v *= n) > kMaxVoxels) return -1;

		Image<RFLOAT> img;
		img.read(fn, true);
		RFLOAT avg, stddev, minval, maxval;
		img().computeStats(avg, stddev, minval, maxval);
		if (n > 1)
		{
			Image<RFLOAT> one;
			one.read(fn, true, n - 1);
		}
	}
	FUZZ_CATCH_ALL
	return 0;
}
