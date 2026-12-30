#pragma once

#include <istream>
#include <vector>

namespace rmgxr {

// The current writer emits sorted, unique v5 keys with six mode bits.
// Validate the whole list before compiling. Fall back to normal on-demand
// construction for partial, stale or excessive caches.
template<class Word>
bool ReadStereoShaderKeys(std::istream& file, unsigned expected, std::vector<Word>& keys)
{
	unsigned version, count;
	if (!(file >> std::hex >> version >> count) || version != expected || count == 0 || count > 128)
		return false;
	std::vector<Word> parsed;
	parsed.reserve(count);
	for (unsigned i = 0; i < count; ++i) {
		Word mux;
		if (!(file >> mux) || (mux >> 62) != 0 || (i && mux <= parsed.back()))
			return false;
		parsed.push_back(mux);
	}
	file >> std::ws;
	if (!file.eof() || file.bad())
		return false;
	keys.swap(parsed);
	return true;
}

} // namespace rmgxr
