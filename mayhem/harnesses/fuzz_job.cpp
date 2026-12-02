// Pipeline job definitions (pipeline_jobs.cpp): RelionJob::read on a job directory, as the GUI,
// relion_pipeliner and relion_schemer load job.star (or the legacy run.job when the first byte
// is odd), then initialise the job type's options.
#include "fuzz_common.h"
#include "src/pipeline_jobs.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1) return -1;
	bool legacy = data[0] & 1;
	std::string dir = fuzz_fresh_dir() + "/";
	fuzz_write_file(dir + (legacy ? "run.job" : "job.star"), data + 1, size - 1);
	try
	{
		RelionJob job;
		bool is_continue = false;
		job.read(dir, is_continue, true);
	}
	FUZZ_CATCH_ALL
	return 0;
}
