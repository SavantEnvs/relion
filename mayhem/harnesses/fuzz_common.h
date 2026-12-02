// Shared helpers for relion's libFuzzer harnesses. relion's parsers take file NAMES (the
// extension picks the format), so each input is written to a file inside a private scratch
// directory under $TMPDIR (created once per process, emptied per input so each run depends only
// on its own input).
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <exception>
#include "src/error.h"

static std::string fuzz_scratch_dir()
{
	static std::string dir;
	if (dir.empty())
	{
		const char *t = getenv("TMPDIR");
		std::string tmpl = std::string((t && *t) ? t : "/tmp") + "/relion_fuzz_XXXXXX";
		char *buf = strdup(tmpl.c_str());
		if (!mkdtemp(buf)) abort();
		dir = buf;
		free(buf);
	}
	return dir;
}

static void fuzz_rm_tree(const std::string &path)
{
	DIR *d = opendir(path.c_str());
	if (!d) return;
	struct dirent *e;
	while ((e = readdir(d)) != nullptr)
	{
		if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
		std::string p = path + "/" + e->d_name;
		struct stat st;
		if (lstat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) { fuzz_rm_tree(p); rmdir(p.c_str()); }
		else unlink(p.c_str());
	}
	closedir(d);
}

// Empty the scratch dir and return it (no trailing slash).
static std::string fuzz_fresh_dir()
{
	std::string d = fuzz_scratch_dir();
	fuzz_rm_tree(d);
	return d;
}

static bool fuzz_write_file(const std::string &path, const uint8_t *data, size_t size)
{
	FILE *f = fopen(path.c_str(), "wb");
	if (!f) abort();
	if (size && fwrite(data, 1, size, f) != size) abort();
	fclose(f);
	return true;
}

// relion reports bad input by throwing RelionError (REPORT_ERROR); that is a rejection, not a bug.
#define FUZZ_CATCH_ALL catch (RelionError &) {} catch (std::exception &) {}
