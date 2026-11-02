// SPDX-License-Identifier: GPL-3.0-or-later
// The parameter blocks lie in the compiled code of their functions, each
// starting with a signature that occurs once: 'MIrc' for checkResource,
// laid out as ResourceCheck in functions/resource-functions.c, 'MIda' for
// the functions of a desk accessory, laid out as DeskAccessoryCheck there,
// with the 68000's two-byte alignment.
#include "functions.h"

#include "error.h"

#include <algorithm>
#include <iterator>

namespace makeinstaller {

namespace {

constexpr std::uint8_t kResourceSignature[] = {'M', 'I', 'r', 'c'};
constexpr std::size_t kResourceBlockSize = 18 + 256;
constexpr std::uint8_t kDeskAccessorySignature[] = {'M', 'I', 'd', 'a'};
constexpr std::size_t kDeskAccessoryBlockSize = 18 + 256 + 32;

// The offset of a block in CODE, where its SIGNATURE occurs once.
std::size_t blockOffset(const Code& code, const std::uint8_t (&signature)[4], std::size_t size, const char* function)
{
    const std::uint8_t *begin = code.bytes, *end = begin + code.size;
    const std::uint8_t* at = std::search(begin, end, std::begin(signature), std::end(signature));
    if (at == end || std::search(at + 1, end, std::begin(signature), std::end(signature)) != end
        || static_cast<std::size_t>(end - at) < size)
        throw Error(std::string(function) + ": its parameter block is not found once in its code");
    return static_cast<std::size_t>(at - begin);
}

std::size_t resourceBlockOffset()
{
    static const std::size_t offset =
        blockOffset(kCheckResourceCode, kResourceSignature, kResourceBlockSize, "checkResource");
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

// Whether CODE is ORIGINAL but for the SIZE bytes after the signature at AT.
bool sameOutside(const std::vector<std::uint8_t>& code, const Code& original, std::size_t at, std::size_t size)
{
    const std::size_t end = at + size;
    return code.size() == original.size && std::equal(code.begin(), code.begin() + at + 4, original.bytes)
           && std::equal(code.begin() + end, code.end(), original.bytes + end);
}

} // namespace

std::vector<std::uint8_t> checkResourceCode(const ResourceCheck& check)
{
    if (check.name.size() > 255)
        throw Error("a resource name is longer than 255 bytes");
    std::vector<std::uint8_t> code(kCheckResourceCode.bytes, kCheckResourceCode.bytes + kCheckResourceCode.size);
    const std::size_t at = resourceBlockOffset();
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
    const std::size_t at = resourceBlockOffset();
    if (!sameOutside(code, kCheckResourceCode, at, kResourceBlockSize))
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

bool DeskAccessoryCheck::operator==(const DeskAccessoryCheck& other) const
{
    return version == other.version && ownedType == other.ownedType && ownedIndex == other.ownedIndex
           && offset == other.offset && place == other.place && name == other.name && file == other.file;
}

std::vector<std::uint8_t> deskAccessoryCode(const Code& function, const DeskAccessoryCheck& check)
{
    if (check.name.size() > 255 || check.file.size() > 31)
        throw Error("a desk accessory name is longer than 255 bytes, or its file name than 31");
    std::vector<std::uint8_t> code(function.bytes, function.bytes + function.size);
    const std::size_t at = blockOffset(function, kDeskAccessorySignature, kDeskAccessoryBlockSize, "desk accessory");
    put(code, at + 4, check.version, 4);
    put(code, at + 8, check.ownedType, 4);
    put(code, at + 12, static_cast<std::uint16_t>(check.ownedIndex), 2);
    put(code, at + 14, static_cast<std::uint16_t>(check.offset), 2);
    put(code, at + 16, static_cast<std::uint16_t>(check.place), 2);
    code[at + 18] = static_cast<std::uint8_t>(check.name.size());
    std::copy(check.name.begin(), check.name.end(), code.begin() + at + 19);
    code[at + 274] = static_cast<std::uint8_t>(check.file.size());
    std::copy(check.file.begin(), check.file.end(), code.begin() + at + 275);
    return code;
}

std::optional<DeskAccessoryCheck> readDeskAccessoryCheck(const Code& function, const std::vector<std::uint8_t>& code)
{
    const std::size_t at = blockOffset(function, kDeskAccessorySignature, kDeskAccessoryBlockSize, "desk accessory");
    if (!sameOutside(code, function, at, kDeskAccessoryBlockSize) || code[at + 274] > 31)
        return std::nullopt;
    DeskAccessoryCheck check;
    check.version = get(code, at + 4, 4);
    check.ownedType = get(code, at + 8, 4);
    check.ownedIndex = static_cast<std::int16_t>(get(code, at + 12, 2));
    check.offset = static_cast<std::int16_t>(get(code, at + 14, 2));
    check.place = static_cast<VersionPlace>(get(code, at + 16, 2));
    check.name.assign(code.begin() + at + 19, code.begin() + at + 19 + code[at + 18]);
    check.file.assign(code.begin() + at + 275, code.begin() + at + 275 + code[at + 274]);
    return check;
}

} // namespace makeinstaller
