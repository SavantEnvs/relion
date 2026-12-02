// PDB coordinate parser Assembly::readPDB (assembly.cpp), as relion_helix_toolbox / relion_pdb
// tools read a model, then writePDB. First byte picks the two readPDB options.
#include "fuzz_common.h"
#include "src/assembly.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1) return -1;
	bool segid = data[0] & 1, sort = data[0] & 2;
	std::string dir = fuzz_fresh_dir();
	std::string fn = dir + "/input.pdb";
	fuzz_write_file(fn, data + 1, size - 1);
	try
	{
		Assembly a;
		a.readPDB(fn, segid, sort);
		a.writePDB(dir + "/out.pdb");
	}
	FUZZ_CATCH_ALL
	return 0;
}
