// STAR metadata parser: MetaDataTable::read (readStar / readStarLoop / readStarList, label lookup,
// value conversion) as every relion program reads a .star file, then write it back out.
#include "fuzz_common.h"
#include <sstream>
#include "src/metadata_table.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	std::string fn = fuzz_fresh_dir() + "/input.star";
	fuzz_write_file(fn, data, size);
	try
	{
		MetaDataTable first;
		first.read(fn);
		std::ostringstream os0;
		first.write(os0);
		std::vector<MetaDataTable> all = MetaDataTable::readAll(fn);
		for (MetaDataTable &md : all)
		{
			std::ostringstream os;
			md.write(os);
		}
	}
	FUZZ_CATCH_ALL
	return 0;
}
