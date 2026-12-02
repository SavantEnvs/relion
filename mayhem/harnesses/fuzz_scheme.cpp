// Scheme files (schemer.cpp): Scheme::read parses scheme.star (float/bool/string variables,
// operators, jobs, edges; operator arguments go through splitString). Runs read-only inside the
// scratch dir, exactly as `relion_schemer --scheme x` reads Schemes/x/scheme.star.
#include "fuzz_common.h"
#include "src/schemer.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	std::string dir = fuzz_fresh_dir();
	std::string sdir = dir + "/Schemes/fuzz";
	mkdir((dir + "/Schemes").c_str(), 0700);
	mkdir(sdir.c_str(), 0700);
	std::string fn = sdir + "/scheme.star";
	fuzz_write_file(fn, data, size);
	try
	{
		Scheme s;
		s.do_read_only = true;
		s.read(false, fn);
		s.write(false, dir + "/out.star");
	}
	FUZZ_CATCH_ALL
	return 0;
}
