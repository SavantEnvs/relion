// Tomography set STAR (jaz/tomography/tomogram_set.cpp): TomogramSet::read — the global table plus
// per-tilt-series tables, as relion_tomo_* programs read --t tomograms.star — then build each
// tomogram's geometry without loading image data.
#include "fuzz_common.h"
#include "src/jaz/tomography/tomogram_set.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	std::string fn = fuzz_fresh_dir() + "/tomograms.star";
	fuzz_write_file(fn, data, size);
	try
	{
		TomogramSet ts;
		if (!ts.read(fn, false)) return 0;
		for (int i = 0; i < ts.size() && i < 8; i++)
		{
			ts.getTomogramName(i);
			ts.getFrameCount(i);
			ts.loadTomogram(i, false);
		}
	}
	FUZZ_CATCH_ALL
	return 0;
}
