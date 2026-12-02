// Symmetry definitions (symmetries.cpp): SymList::read_sym_file, as every relion program that takes
// --sym does. Its argument is either a symmetry FILE (rot_axis / mirror_plane / inversion lines) or,
// when no such file exists, a point-group NAME (C7, D3, I2, O, T, ...) parsed by isSymmetryGroup and
// expanded by fill_symmetry_class.
//
// This is a FILE-INPUT program (Mayhemfile `/mayhem/fuzz_symmetry @@`), not a libFuzzer harness, on
// purpose: fill_symmetry_class ends the process with exit(0) for some group names, and shallow
// upstream defects in read_sym_file (a blank line -> strcmp(NULL) at symmetries.cpp:138; a rot_axis
// fold < 1 -> heap-buffer-overflow at :219) are reached by one- or two-byte inputs, which stopped an
// in-process libFuzzer target before it could fuzz. Each input runs in its own process, so those are
// reported as defects and the run continues. No input is filtered before upstream runs.
//
// The first input byte picks the mode; the rest is the symmetry file content (odd: no) or the group
// name (odd: yes). The name is passed bare, as `--sym C7` is; read_sym_file fopen()s it first, so the
// program runs in a fresh scratch directory where no file of that name exists.
#include "fuzz_common.h"
#include "src/symmetries.h"
#include <vector>

// fill_symmetry_class exit(0)s for some names; remove the scratch dir on that path too.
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
	std::string arg;
	if (data[0] & 1)
		arg.assign((const char *)data.data() + 1, data.size() - 1);
	else
	{
		arg = dir + "/input.sym";
		fuzz_write_file(arg, data.data() + 1, data.size() - 1);
	}
	try
	{
		SymList SL;
		SL.read_sym_file(arg);
		Matrix2D<RFLOAT> L, R;
		for (int i = 0; i < SL.SymsNo(); i++) SL.get_matrices(i, L, R);
	}
	FUZZ_CATCH_ALL
	return 0;
}
