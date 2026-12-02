// Local-symmetry definition files (local_symmetry.cpp), as relion_localsym and
// relion_refine --local_symmetry read them:
//   - a plain-text DM-format file (MASKFILENAME / ROTA EULER|POLAR|MATRIX / OMAT / TRAN lines):
//     parseDMFormatMasksAndOperators then readDMFormatMasksAndOperators, then the converted
//     operators are written back as STAR (what `relion_localsym --txt2rln` does);
//   - a RELION-format STAR file with operators: readRelionFormatMasksAndOperators (the reader
//     relion_refine --local_symmetry and relion_particle_symmetry_expand use);
//   - a RELION-format STAR file of masks without operators: readRelionFormatMasksWithoutOperators
//     (relion_localsym --i_mask_info for operator searches).
//
// The first input byte picks the reader (byte % 3, in the order above); the rest is the file.
//
// This is a FILE-INPUT program (Mayhemfile `/mayhem/fuzz_localsym @@`), not a libFuzzer harness,
// on purpose: readDMFormatMasksAndOperators takes words[0] of a tokenized line without checking it
// has any word, so a 13-byte input ("MASKFILENAME\n") already dereferences an empty vector; as with
// fuzz_symmetry, such shallow upstream defects stop an in-process libFuzzer target before it can
// fuzz. Each input runs in its own process, so they are reported as defects and the run continues.
// No input is filtered before upstream runs.
//
// The DM reader requires each named mask file to exist (it only checks exists(), never opens it).
// The program runs in a fresh scratch directory that holds two empty files, mask1.mrc and
// mask2.mrc, standing in for the user's masks, so relative mask names in an input can resolve.
#include "fuzz_common.h"
#include "src/local_symmetry.h"
#include <vector>

static void cleanup_scratch()
{
	std::string dir = fuzz_scratch_dir();
	fuzz_rm_tree(dir);
	rmdir(dir.c_str());
}

int main(int argc, char **argv)
{
	if (argc < 2) { fprintf(stderr, "usage: %s <input>\n", argv[0]); return 2; }
	FILE *f = fopen(argv[1], "rb");
	if (f == nullptr) { perror(argv[1]); return 2; }
	std::vector<uint8_t> data;
	uint8_t buf[4096];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0) data.insert(data.end(), buf, buf + n);
	fclose(f);
	if (data.empty()) return 0;

	std::string dir = fuzz_fresh_dir();
	atexit(cleanup_scratch);
	if (chdir(dir.c_str()) != 0) abort();
	fuzz_write_file(dir + "/mask1.mrc", nullptr, 0);
	fuzz_write_file(dir + "/mask2.mrc", nullptr, 0);

	const int mode = data[0] % 3;
	const std::string in = dir + (mode == 0 ? "/input.txt" : "/input.star");
	fuzz_write_file(in, data.data() + 1, data.size() - 1);
	try
	{
		std::vector<FileName> masks;
		std::vector<std::vector<Matrix1D<RFLOAT> > > ops;
		if (mode == 0)
		{
			FileName parsed = in + ".parsed";
			parseDMFormatMasksAndOperators(in, parsed);
			readDMFormatMasksAndOperators(parsed, masks, ops, 1., false);
			writeRelionFormatMasksAndOperators(dir + "/out.star", masks, ops, 1.);
		}
		else if (mode == 1)
		{
			std::vector<std::vector<RFLOAT> > weights;
			readRelionFormatMasksAndOperators(in, masks, ops, weights, 1., false);
			writeRelionFormatMasksAndOperators(dir + "/out.star", masks, ops, 1.);
		}
		else
		{
			std::vector<std::vector<FileName> > op_masks;
			readRelionFormatMasksWithoutOperators(in, masks, ops, op_masks, true, false);
		}
	}
	FUZZ_CATCH_ALL
	return 0;
}
