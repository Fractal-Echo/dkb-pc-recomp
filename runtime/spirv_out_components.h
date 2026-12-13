#pragma once
#include <stdint.h>

// The components of colour outputs 0-7 that fragment module w (n words) can store to: four bits per Location, bit c of
// nibble l set when component c of the Output variable at Location l may be written (spirv_out_components.c). The
// answer errs towards "written": every bit is set for a Location without a variable, for a variable the scan does not
// follow exactly, and for a module it cannot read. A clear bit therefore means that no instruction of the module stores
// to that component.
uint32_t spirv_output_components(const uint32_t *w, uint64_t n);
