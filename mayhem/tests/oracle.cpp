// Known-answer checks over relion's file readers (normal flags; run by mayhem/test.sh).
// Each check prints "PASS <name>" or "FAIL <name>: why"; the process exits non-zero on any FAIL.
#include <cstdio>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>
#include <unistd.h>
#include "src/metadata_table.h"
#include "src/image.h"
#include "src/assembly.h"
#include "src/strings.h"
#include "src/symmetries.h"

static int failures = 0;
static void check(bool ok, const char *name, const std::string &why = "")
{
	if (ok) printf("PASS %s\n", name);
	else { printf("FAIL %s: %s\n", name, why.c_str()); failures++; }
}

int main(int argc, char **argv)
{
	std::string dir = argc > 1 ? argv[1] : ".";

	try {
		std::string fn = dir + "/oracle.star";
		std::ofstream(fn) << "data_particles\n\nloop_\n_rlnImageName #1\n_rlnDefocusU #2\n"
		                     "1@a.mrcs 10000.5\n2@a.mrcs 20000.25\n3@b.mrcs 30000\n";
		MetaDataTable md;
		long n = md.read(fn);
		std::string name; RFLOAT du = 0;
		md.getValue(EMDL_IMAGE_NAME, name, 1);
		md.getValue(EMDL_CTF_DEFOCUSU, du, 1);
		check(n == 3 && md.numberOfObjects() == 3 && name == "2@a.mrcs" && std::fabs(du - 20000.25) < 1e-6,
		      "star_read", "n=" + std::to_string(n) + " name=" + name + " du=" + std::to_string(du));
	} catch (RelionError &e) { check(false, "star_read", e.msg); }

	try {
		std::string fn = dir + "/oracle.mrc";
		Image<RFLOAT> out(5, 4);
		for (int i = 0; i < 20; i++) out().data[i] = i * 0.5;
		out.write(fn);
		Image<RFLOAT> in;
		in.read(fn);
		check(XSIZE(in()) == 5 && YSIZE(in()) == 4 && std::fabs(in().data[7] - 3.5) < 1e-6 &&
		      std::fabs(in().data[19] - 9.5) < 1e-6, "mrc_roundtrip",
		      std::to_string(XSIZE(in())) + "x" + std::to_string(YSIZE(in())));
	} catch (RelionError &e) { check(false, "mrc_roundtrip", e.msg); }

	try {
		std::string fn = dir + "/oracle.pdb";
		std::ofstream(fn) <<
			"ATOM      1  N   ALA A   1      11.104   6.134  -6.504  1.00  0.00           N\n"
			"ATOM      2  CA  ALA A   1      11.639   6.071  -5.147  1.00  0.00           C\n"
			"ATOM      3  N   GLY A   2      12.000   7.000  -4.000  1.00  0.00           N\n"
			"ATOM      4  N   GLY B   1      20.000   7.000  -4.000  1.00  0.00           N\n"
			"END\n";
		Assembly a;
		a.readPDB(fn);
		check(a.numberOfMolecules() == 2 && a.numberOfResidues() == 3 && a.numberOfAtoms() == 4,
		      "pdb_read", "mol=" + std::to_string(a.numberOfMolecules()) + " res=" +
		      std::to_string(a.numberOfResidues()) + " atoms=" + std::to_string(a.numberOfAtoms()));
	} catch (RelionError &e) { check(false, "pdb_read", e.msg); }

	{
		std::vector<std::string> v;
		splitString("alpha,beta,,gamma", ",", v);
		check(v.size() == 3 && v[0] == "alpha" && v[2] == "gamma", "split_string",
		      "n=" + std::to_string(v.size()));
	}

	try {
		SymList sl;
		int n = sl.read_sym_file("C4");
		check(sl.SymsNo() == 3, "symmetry_c4", "SymsNo=" + std::to_string(sl.SymsNo()) + " ret=" + std::to_string(n));
	} catch (RelionError &e) { check(false, "symmetry_c4", e.msg); }

	printf("oracle: %d failure(s)\n", failures);
	return failures ? 1 : 0;
}
