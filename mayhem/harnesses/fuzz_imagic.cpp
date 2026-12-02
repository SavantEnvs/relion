// IMAGIC reader (rwIMAGIC.h) through Image<RFLOAT>::read("x.hed"): the input is split into the
// .hed header file (first byte * 1024 bytes, at least 1024) and the .img data file (the rest).
#include "fuzz_common.h"
#include "src/image.h"

static const unsigned long long kMaxVoxels = 1ULL << 24; // see fuzz_image.cpp

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1) return -1;
	size_t hed = (size_t)(1 + (data[0] & 7)) * 1024;
	data++; size--;
	if (hed > size) hed = size;
	std::string dir = fuzz_fresh_dir();
	fuzz_write_file(dir + "/input.hed", data, hed);
	fuzz_write_file(dir + "/input.img", data + hed, size - hed);
	try
	{
		Image<RFLOAT> hdr;
		hdr.read(dir + "/input.hed", false);
		int x, y, z; long int n;
		hdr.getDimensions(x, y, z, n);
		if (x <= 0 || y <= 0 || z <= 0 || n <= 0) return -1;
		unsigned long long v = (unsigned long long)x * y;
		if (v > kMaxVoxels || (v *= z) > kMaxVoxels || (v *= n) > kMaxVoxels) return -1;
		Image<RFLOAT> img;
		img.read(dir + "/input.hed", true);
	}
	FUZZ_CATCH_ALL
	return 0;
}
