#pragma once
#include "uCodes/F3DEX2CBFD.h"

namespace rmgxr::conker {
// TRI4 uses the low nibble of its opcode for vertex data. All 16
// encodings share the same handler and carry no state changes.
constexpr bool Tri4(unsigned cmd)
{
    return cmd >= F3DEX2CBFD_TRI4 && cmd < F3DEX2CBFD_TRI4 + 16;
}

constexpr bool Opaque(bool opaqueDepth, bool forceBlend, bool alphaCompare, bool coverageAlpha)
{
    return opaqueDepth && !forceBlend && !alphaCompare && !coverageAlpha;
}

// A larger run lost the coplanar logo shadow in both eyes in the
// opening scene. Bound every run to six TRI4 commands. Flat
// shading and coverage use per-triangle attributes on shared vertices.
constexpr bool CanAppend(unsigned current, unsigned next, unsigned indices,
                         bool smooth, bool coverage, bool worldDepth)
{
    return Tri4(current) && Tri4(next) && smooth && !coverage && worldDepth &&
           indices > 0 && indices <= 72 - 12;
}
}
