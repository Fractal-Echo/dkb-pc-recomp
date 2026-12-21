// Which components of its colour outputs a fragment module stores to.
//
// The game's shader header carries an output map with one bit per component, and the translator stores only the
// components in it (Ryujinx, EmitterContext.PrepareForReturn; its Translator.EmitOutputsInitialization leaves fragment
// outputs uninitialised on purpose). Vulkan leaves a component the shader never stores undefined, and the driver then
// writes whatever its register holds. Bananza's frost shader in the Freezer Layer stores all of output 0 and only
// components 1 and 2 of output 1, an RGBA8 target: on RADV the other two channels took leftovers of the shader's own
// arithmetic, which showed as red splashes that came and went with the compiler's instruction order (issue #524).
// vk_pipeline.c (target_wmask_with) clears the colour write mask of the components reported here as never stored, the
// same way it already does for a whole target outside the output map.
//
// Assumption behind the scan: in the modules we get, an Output variable is written only by OpStore to the variable or
// to an OpAccessChain of it with one constant index. Everything else inside a function that names the variable or such
// a chain (a variable index, a function call, a copy, a select) makes the whole variable count as written, so a module
// that breaks the assumption keeps NVN's full write mask instead of losing a channel.
#include "spirv_out_components.h"

#include <stdlib.h>

// SPIR-V 1.6 specification, section 3.
enum { OC_LINE = 8, OC_EXT_INST = 12, OC_TYPE_INT = 21, OC_TYPE_FLOAT = 22, OC_TYPE_VECTOR = 23, OC_TYPE_POINTER = 32,
       OC_CONSTANT = 43, OC_FUNCTION = 54, OC_FUNCTION_END = 56, OC_VARIABLE = 59, OC_LOAD = 61, OC_STORE = 62,
       OC_ACCESS_CHAIN = 65, OC_IN_BOUNDS_ACCESS_CHAIN = 66, OC_DECORATE = 71, OC_VECTOR_SHUFFLE = 79,
       OC_COMPOSITE_EXTRACT = 81, OC_COMPOSITE_INSERT = 82, OC_IMAGE_SAMPLE_IMPLICIT_LOD = 87, OC_IMAGE_WRITE = 99,
       OC_LOOP_MERGE = 246, OC_SELECTION_MERGE = 247, OC_BRANCH_CONDITIONAL = 250, OC_SWITCH = 251,
       OC_DEC_LOCATION = 30, OC_DEC_COMPONENT = 31, OC_DEC_INDEX = 32, OC_SC_OUTPUT = 3 };

// How many leading operands of an instruction inside a function are ids, for the instructions whose other operands are
// literal numbers (indexes, masks, weights); UINT32_MAX when every operand is an id. A literal that
// happens to equal a tracked id would only make that variable count as written, but with small ids and small literals
// that would be common enough to switch the scan off for real shaders. Instructions not listed here and carrying a
// literal can still do so: that errs on the safe side.
static uint32_t id_operands(uint32_t op) {
    switch (op) {
    case OC_LINE: case OC_FUNCTION: case OC_VARIABLE: case OC_LOOP_MERGE: case OC_SELECTION_MERGE: return 0;
    case OC_VECTOR_SHUFFLE: return 4;        // result type, result, two vectors; then component numbers
    case OC_COMPOSITE_EXTRACT: return 3;     // result type, result, composite; then indexes
    case OC_COMPOSITE_INSERT: return 4;      // result type, result, object, composite; then indexes
    case OC_BRANCH_CONDITIONAL: return 3;    // condition and two labels; then branch weights
    case OC_SWITCH: return 2;                // selector and default label; then literal and label pairs
    default: break;
    }
    // Image reads and writes take values, never a pointer to an output, and end in an image-operands mask.
    if (op >= OC_IMAGE_SAMPLE_IMPLICIT_LOD && op <= OC_IMAGE_WRITE) return 0;
    return UINT32_MAX;
}

#define OC_ALL 0xffffffffu

typedef struct {
    uint8_t comps;     // types: components of a 32-bit scalar (1) or a vector of them (2-4); 0 for any other type
    uint8_t is_int;    // types: a 32-bit integer scalar, the type of a usable index constant
    uint8_t loc;       // variables: Location + 1 when decorated with one below 8
    uint8_t odd;       // variables: decorated with Component or Index, which the scan does not follow
    uint8_t slot;      // tracked Output variables: Location + 1; chains: the Location + 1 of their variable
    uint8_t chain;     // access chains of a tracked variable with one constant index: that index + 1
    uint8_t index;     // integer constants below 4: value + 1
    uint32_t pointee;  // Output pointers: the type pointed to
} OcId;

uint32_t spirv_output_components(const uint32_t *w, uint64_t n) {
    if (!w || n < 5 || w[0] != 0x07230203u) return OC_ALL;
    uint32_t bound = w[3];
    if (!bound || bound > (1u << 20)) return OC_ALL;
    OcId *id = calloc(bound, sizeof *id);
    if (!id) return OC_ALL;
    uint8_t n_vars[8] = {0}, width[8] = {0};   // per Location: Output variables seen, components of the tracked one
    uint8_t written[8] = {0}, all[8] = {0};    // per Location: components stored to; set when the scan gave up on it
    uint32_t out = OC_ALL;
    // Types, constants, decorations and variables. Decorations come before the types and the variables they name
    // (section 2.4, Logical Layout of a Module), so one pass in file order sees them in time.
    for (uint64_t i = 5; i < n;) {
        uint32_t op = w[i] & 0xffff, len = w[i] >> 16;
        if (!len || i + len > n) goto out;
        const uint32_t *a = w + i + 1;
        if (op == OC_DECORATE && len >= 3 && a[0] < bound) {
            if (a[1] == OC_DEC_LOCATION && len >= 4) id[a[0]].loc = a[2] < 8 ? (uint8_t)(a[2] + 1) : 0;
            else if (a[1] == OC_DEC_COMPONENT || a[1] == OC_DEC_INDEX) id[a[0]].odd = 1;
        } else if ((op == OC_TYPE_INT && len >= 4) || (op == OC_TYPE_FLOAT && len >= 3)) {
            if (a[0] < bound && a[1] == 32) id[a[0]].comps = 1, id[a[0]].is_int = op == OC_TYPE_INT;
        } else if (op == OC_TYPE_VECTOR && len >= 4 && a[0] < bound && a[1] < bound) {
            if (id[a[1]].comps == 1 && a[2] >= 2 && a[2] <= 4) id[a[0]].comps = (uint8_t)a[2];
        } else if (op == OC_TYPE_POINTER && len >= 4 && a[0] < bound && a[1] == OC_SC_OUTPUT) {
            id[a[0]].pointee = a[2];
        } else if (op == OC_CONSTANT && len == 4 && a[0] < bound && a[1] < bound) {
            if (id[a[0]].is_int && a[2] < 4) id[a[1]].index = (uint8_t)(a[2] + 1);
        } else if (op == OC_VARIABLE && len >= 4 && a[0] < bound && a[1] < bound && a[2] == OC_SC_OUTPUT) {
            uint32_t var = a[1], l = id[var].loc;
            if (!l) { i += len; continue; }   // a built-in, or a Location past the eight colour targets
            l--;
            uint32_t t = id[a[0]].pointee < bound ? id[a[0]].pointee : 0;
            if (n_vars[l] < 2) n_vars[l]++;
            // An initializer defines every component; a type other than a 32-bit scalar or vector, a Component or
            // Index decoration and a second variable at the Location are layouts the scan does not follow.
            if (len > 4 || !id[t].comps || id[var].odd || n_vars[l] > 1) all[l] = 1;
            else id[var].slot = (uint8_t)(l + 1), width[l] = id[t].comps;
        }
        i += len;
    }
    // Every use of a tracked variable or of a chain into it, inside the functions: before them a module only declares.
    int in_function = 0;
    for (uint64_t i = 5; i < n;) {
        uint32_t op = w[i] & 0xffff, len = w[i] >> 16;
        const uint32_t *a = w + i + 1;
        uint32_t first = 0, last = len - 1;   // operands [first, last) are checked for a use the scan does not follow
        if (op == OC_FUNCTION) in_function = 1;
        else if (op == OC_FUNCTION_END) in_function = 0;
        if (!in_function) { i += len; continue; }
        if (op == OC_LOAD && len >= 4) {
            last = 0;   // a read
        } else if (op == OC_STORE && len >= 3) {
            const OcId *p = a[0] < bound ? &id[a[0]] : NULL;
            if (p && p->slot && p->chain) written[p->slot - 1] |= (uint8_t)(1u << (p->chain - 1));
            else if (p && p->slot) written[p->slot - 1] = 0xf;
            first = 1, last = 2;   // the stored object; a memory-access literal may follow
        } else if ((op == OC_ACCESS_CHAIN || op == OC_IN_BOUNDS_ACCESS_CHAIN) && len >= 4) {
            const OcId *base = a[2] < bound ? &id[a[2]] : NULL;
            if (base && base->slot && !base->chain && a[1] < bound && !id[a[1]].slot) {
                uint32_t l = base->slot - 1u;
                uint8_t c = len == 5 && a[3] < bound ? id[a[3]].index : 0;
                if (c && c <= width[l]) id[a[1]].slot = base->slot, id[a[1]].chain = c;
                else all[l] = 1;   // a variable index, more than one index or an index past the vector
                last = 0;
            } else first = 2;      // a chain of a chain, or a result id used twice: counted as a use below
        } else if (op == OC_EXT_INST && len >= 5) {
            first = 4;   // past the result, the set and the instruction number: Modf and Frexp write through a pointer
        } else {
            uint32_t ids = id_operands(op);
            if (ids < last) last = ids;
        }
        for (uint32_t k = first; k < last; k++)
            if (a[k] < bound && id[a[k]].slot) all[id[a[k]].slot - 1] = 1;
        i += len;
    }
    for (int l = 0; l < 8; l++) {
        if (!n_vars[l] || all[l] || !width[l]) continue;
        uint32_t beyond = 0xfu & ~((1u << width[l]) - 1u);   // components the variable's type does not have stay set
        out &= ~(0xfu << (4 * l)) | ((written[l] | beyond) << (4 * l));
    }
out:
    free(id);
    return out;
}
