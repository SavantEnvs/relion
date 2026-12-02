// Particle / micrograph STAR with optics groups (jaz/single_particle/obs_model.cpp):
// ObservationModel::loadSafely — version check, optics table validation, legacy 3.0 conversion —
// the entry point relion's refinement, polishing and CTF-refine programs use for --i.
#include "fuzz_common.h"
#include "src/jaz/single_particle/obs_model.h"

static const char *kTables[] = {"particles", "micrographs", "movies", "discover"};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1) return -1;
	const char *table = kTables[data[0] & 3];
	std::string fn = fuzz_fresh_dir() + "/input.star";
	fuzz_write_file(fn, data + 1, size - 1);
	try
	{
		ObservationModel om;
		MetaDataTable parts;
		ObservationModel::loadSafely(fn, om, parts, table, 0, false);
	}
	FUZZ_CATCH_ALL
	return 0;
}
