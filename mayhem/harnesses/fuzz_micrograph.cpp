// Motion-correction metadata STAR (micrograph_model.cpp): Micrograph(fn.star) -> Micrograph::read (general block,
// global shifts, hot pixels, ThirdOrderPolynomialModel), then query shifts per frame.
#include "fuzz_common.h"
#include "src/micrograph_model.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	std::string fn = fuzz_fresh_dir() + "/input.star";
	fuzz_write_file(fn, data, size);
	try
	{
		Micrograph m(fn);  // a .star name makes the constructor call Micrograph::read
		int n = m.getNframes();
		for (int f = 1; f <= n && f <= 64; f++)
		{
			RFLOAT sx, sy;
			m.getShiftAt(f, 10, 10, sx, sy, true);
		}
	}
	FUZZ_CATCH_ALL
	return 0;
}
