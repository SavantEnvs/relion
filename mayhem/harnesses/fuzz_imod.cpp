// IMOD alignment import (jaz/tomography/imod_import.cpp): ImodImport::import, as
// relion_tomo_import_tomograms reads an IMOD project directory: newst.com and tilt.com (command
// scripts naming the .xf/.tlt files, sizes, binning, EXCLUDELIST, SHIFT), the .xf affine
// transforms and the .tlt tilt angles. Input layout: byte 0 = flags (flipYZ/flipZ/flipAngles/ali/
// aliSize), byte 1 = tilt count (1..32) of the stack, then four sections separated by "\n@@\n":
// newst.com, tilt.com, ts.xf, ts.tlt. The tilt-series stack is a fixed header-only MRC of 64x64xN
// (import() only reads its size).
#include "fuzz_common.h"
#include "src/jaz/tomography/imod_import.h"

static void write_mrc_header(const std::string &fn, int n, int nz)
{
	uint8_t h[1024] = {0};
	int32_t v[4] = {n, n, nz, 2};               // nx ny nz mode(float)
	memcpy(h, v, sizeof v);
	int32_t mxyz[3] = {n, n, nz};
	memcpy(h + 28, mxyz, sizeof mxyz);
	float cell[3] = {(float)n, (float)n, (float)nz};
	memcpy(h + 40, cell, sizeof cell);
	int32_t axes[3] = {1, 2, 3};
	memcpy(h + 64, axes, sizeof axes);
	memcpy(h + 208, "MAP ", 4);
	h[212] = 0x44; h[213] = 0x44;               // little-endian machine stamp
	fuzz_write_file(fn, h, sizeof h);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 2) return -1;
	const uint8_t flags = data[0];
	const int nz = 1 + data[1] % 32;
	std::string in((const char *)data + 2, size - 2);
	static const char *names[4] = {"newst.com", "tilt.com", "ts.xf", "ts.tlt"};
	std::string dir = fuzz_fresh_dir();
	size_t p = 0;
	for (int i = 0; i < 4; i++)
	{
		size_t q = (i < 3) ? in.find("\n@@\n", p) : std::string::npos;
		std::string part = in.substr(p, q == std::string::npos ? std::string::npos : q - p);
		fuzz_write_file(dir + "/" + names[i], (const uint8_t *)part.data(), part.size());
		if (q == std::string::npos) { p = in.size(); }
		else p = q + 4;
	}
	write_mrc_header(dir + "/ts.mrc", 64, nz);
	try
	{
		ImodImport ii;
		ii.inDir = dir;
		ii.newstComFn = "newst.com";
		ii.tltComFn = "tilt.com";
		ii.tsFn = dir + "/ts.mrc";
		ii.thicknessCmd = -1.0;
		ii.flipYZ = flags & 1; ii.flipZ = flags & 2; ii.flipAngles = flags & 4;
		ii.ali = flags & 8; ii.aliSize = flags & 16;
		ii.offset3Dx = ii.offset3Dy = ii.offset3Dz = 0.0;
		ImodImport::Mapping m = ii.import();
		(void)m;
	}
	FUZZ_CATCH_ALL
	return 0;
}
