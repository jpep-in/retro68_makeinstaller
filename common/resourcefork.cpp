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

std::vector<Resource> readResources(const std::vector<std::uint8_t>& fork)
{
    std::vector<Resource> resources;
    if (fork.empty())
        return resources;
    Reader r{fork};
    const std::size_t dataStart = r.get(0, 4);
    const std::size_t map = r.get(4, 4);
    const std::size_t types = map + r.get(map + 24, 2);
    const std::size_t names = map + r.get(map + 26, 2);
    const int typeCount = static_cast<std::int16_t>(r.get(types, 2)) + 1; // stored minus one
    for (int t = 0; t < typeCount; ++t) {
        const std::size_t entry = types + 2 + 8 * t;
        const int refCount = static_cast<int>(r.get(entry + 4, 2)) + 1;
        const std::size_t refs = types + r.get(entry + 6, 2);
        for (int k = 0; k < refCount; ++k) {
            const std::size_t ref = refs + 12 * k;
            const std::size_t at = dataStart + (r.get(ref + 4, 4) & 0xFFFFFF);
            const std::size_t length = r.get(at, 4);
            r.get(at + 4, 0); // the data must start inside the fork
            if (fork.size() - at - 4 < length)
                throw Error("malformed resource fork: a resource runs past the end");
            std::string name;
            if (const std::size_t nameAt = r.get(ref + 2, 2); nameAt != 0xFFFF) {
                const std::size_t start = names + nameAt, size = r.get(start, 1);
                if (fork.size() - start - 1 < size)
                    throw Error("malformed resource fork: a name runs past the end");
                name.assign(fork.begin() + start + 1, fork.begin() + start + 1 + size);
            }
            resources.push_back({r.get(entry, 4), static_cast<std::int16_t>(r.get(ref, 2)),
                                 std::vector<std::uint8_t>(fork.begin() + at + 4, fork.begin() + at + 4 + length),
                                 name, static_cast<std::uint8_t>(r.get(ref + 4, 1))});
        }
    }
    return resources;
}

std::optional<std::vector<std::uint8_t>> findResource(const std::vector<std::uint8_t>& fork, std::uint32_t type,
                                                      std::int16_t id)
{
    for (Resource& r : readResources(fork))
        if (r.type == type && r.id == id)
            return std::move(r.data);
    return std::nullopt;
}

} // namespace makeinstaller
