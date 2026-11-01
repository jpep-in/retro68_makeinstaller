// SPDX-License-Identifier: GPL-3.0-or-later
// The parameter block of checkResource lies in its compiled code; it starts
// with the signature 'MIrc' and is laid out as ResourceCheck in
// functions/resource-functions.c, with the 68000's two-byte alignment.
#include "functions.h"

#include "error.h"

#include <algorithm>
#include <iterator>

namespace makeinstaller {

namespace {

constexpr std::uint8_t kSignature[] = {'M', 'I', 'r', 'c'};
constexpr std::size_t kBlockSize = 18 + 256;

// The offset of the block in kCheckResourceCode, where its signature occurs once.
std::size_t blockOffset()
{
    static const std::size_t offset = [] {
        const std::uint8_t *begin = kCheckResourceCode.bytes, *end = begin + kCheckResourceCode.size;
        const std::uint8_t* at = std::search(begin, end, std::begin(kSignature), std::end(kSignature));
        if (at == end || std::search(at + 1, end, std::begin(kSignature), std::end(kSignature)) != end
            || static_cast<std::size_t>(end - at) < kBlockSize)
            throw Error("checkResource: its parameter block is not found once in its code");
        return static_cast<std::size_t>(at - begin);
    }();
    return offset;
}

void put(std::vector<std::uint8_t>& code, std::size_t at, std::uint32_t value, int size)
{
    for (int k = size - 1; k >= 0; --k, value >>= 8)
        code[at + k] = static_cast<std::uint8_t>(value);
}

std::uint32_t get(const std::vector<std::uint8_t>& code, std::size_t at, int size)
{
    std::uint32_t value = 0;
    for (int k = 0; k < size; ++k)
        value = value << 8 | code[at + k];
    return value;
}

} // namespace

std::vector<std::uint8_t> checkResourceCode(const ResourceCheck& check)
{
    if (check.name.size() > 255)
        throw Error("a resource name is longer than 255 bytes");
    std::vector<std::uint8_t> code(kCheckResourceCode.bytes, kCheckResourceCode.bytes + kCheckResourceCode.size);
    const std::size_t at = blockOffset();
    put(code, at + 4, check.type, 4);
    put(code, at + 8, static_cast<std::uint16_t>(check.id), 2);
    put(code, at + 10, static_cast<std::uint16_t>(check.place), 2);
    put(code, at + 12, check.byName, 2);
    put(code, at + 14, check.version, 4);
    code[at + 18] = static_cast<std::uint8_t>(check.name.size());
    std::copy(check.name.begin(), check.name.end(), code.begin() + at + 19);
    return code;
}

std::optional<ResourceCheck> readResourceCheck(const std::vector<std::uint8_t>& code)
{
    const std::size_t at = blockOffset(), end = at + kBlockSize;
    const std::uint8_t* original = kCheckResourceCode.bytes;
    if (code.size() != kCheckResourceCode.size || !std::equal(code.begin(), code.begin() + at + 4, original)
        || !std::equal(code.begin() + end, code.end(), original + end))
        return std::nullopt;
    ResourceCheck check;
    check.type = get(code, at + 4, 4);
    check.id = static_cast<std::int16_t>(get(code, at + 8, 2));
    check.place = static_cast<VersionPlace>(get(code, at + 10, 2));
    check.byName = get(code, at + 12, 2) != 0;
    check.version = get(code, at + 14, 4);
    check.name.assign(code.begin() + at + 19, code.begin() + at + 19 + code[at + 18]);
    return check;
}

} // namespace makeinstaller
