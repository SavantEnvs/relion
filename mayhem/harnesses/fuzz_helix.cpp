// Helical tube / segment coordinate importers (helix.cpp), as relion_helix_toolbox and the
// helical particle-extraction path turn picker output into segment STAR tables: RELION start-end
// STAR, RELION segment STAR, XIMDISP .coords, EMAN .box (tubes and segments). First input byte
// picks the converter; the rest is the coordinate file. Micrograph/box parameters are fixed at
// realistic values (1000 px micrograph, 100 px box, 1 A/px, 4.75 A rise).
#include "fuzz_common.h"
#include "src/helix.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1) return -1;
	int mode = data[0] % 6;
	bool bimodal = data[0] & 0x10;
	static const char *ext[6] = {".star", ".star", ".coords", ".coords", ".box", ".box"};
	FileName fn = fuzz_fresh_dir() + "/input" + ext[mode];
	fuzz_write_file(fn, data + 1, size - 1);
	try
	{
		MetaDataTable md;
		int nseg = 0, ntube = 0;
		const RFLOAT X = 1000., Y = 1000., Z = 1000., box = 100., pix = 1., rise = 4.75;
		switch (mode)
		{
		case 0: convertHelicalTubeCoordsToMetaDataTable(fn, md, nseg, ntube, 1, rise, pix, X, Y, box, bimodal); break;
		case 1: convertHelicalSegmentCoordsToMetaDataTable(fn, md, nseg, data[0] & 0x20, X, Y, Z, box, bimodal); break;
		case 2: convertXimdispHelicalTubeCoordsToMetaDataTable(fn, md, nseg, ntube, 1, rise, pix, X, Y, box, bimodal); break;
		case 3: convertXimdispHelicalSegmentCoordsToMetaDataTable(fn, md, nseg, ntube, pix, X, Y, box, bimodal); break;
		case 4: convertEmanHelicalTubeCoordsToMetaDataTable(fn, md, nseg, ntube, 1, rise, pix, X, Y, box, bimodal); break;
		case 5: convertEmanHelicalSegmentCoordsToMetaDataTable(fn, md, nseg, ntube, pix, X, Y, box, bimodal); break;
		}
	}
	FUZZ_CATCH_ALL
	return 0;
}
