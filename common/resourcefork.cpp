// SPDX-License-Identifier: GPL-3.0-or-later
// A resource fork starts with the offsets of its data and of its map. The
// map holds a list of types, each with a list of references (ID, name,
// attributes, offset of the data); each resource's data is preceded by its
// length.
#include "resourcefork.h"

#include "error.h"

namespace makeinstaller {

namespace {

// Bounds-checked big-endian reads: every offset comes from the file.
struct Reader {
    const std::vector<std::uint8_t>& bytes;

    std::uint32_t get(std::size_t at, int size) const
    {
        if (at > bytes.size() || bytes.size() - at < static_cast<std::size_t>(size))
            throw Error("malformed resource fork: offset " + std::to_string(at) + " is past the end");
        std::uint32_t value = 0;
        for (int k = 0; k < size; ++k)
            value = value << 8 | bytes[at + k];
        return value;
    }
};

} // namespace

std::optional<std::vector<std::uint8_t>> findResource(const std::vector<std::uint8_t>& fork, std::uint32_t type,
                                                      std::int16_t id)
{
    if (fork.empty())
        return std::nullopt;
    Reader r{fork};
    const std::size_t dataStart = r.get(0, 4);
    const std::size_t map = r.get(4, 4);
    const std::size_t types = map + r.get(map + 24, 2);
    const int typeCount = static_cast<std::int16_t>(r.get(types, 2)) + 1; // stored minus one
    for (int t = 0; t < typeCount; ++t) {
        const std::size_t entry = types + 2 + 8 * t;
        if (r.get(entry, 4) != type)
            continue;
        const int refCount = static_cast<int>(r.get(entry + 4, 2)) + 1;
        const std::size_t refs = types + r.get(entry + 6, 2);
        for (int k = 0; k < refCount; ++k) {
            const std::size_t ref = refs + 12 * k;
            if (static_cast<std::int16_t>(r.get(ref, 2)) != id)
                continue;
            const std::size_t at = dataStart + (r.get(ref + 4, 4) & 0xFFFFFF);
            const std::size_t length = r.get(at, 4);
            r.get(at + 4, 0); // the data must start inside the fork
            if (fork.size() - at - 4 < length)
                throw Error("malformed resource fork: a resource runs past the end");
            return std::vector<std::uint8_t>(fork.begin() + at + 4, fork.begin() + at + 4 + length);
        }
    }
    return std::nullopt;
}

} // namespace makeinstaller
