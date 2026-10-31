// SPDX-License-Identifier: GPL-3.0-or-later
// MacBinary II: a 128-byte header, then each fork padded to 128 bytes.
#include "macbinary.h"

#include "error.h"

#include <algorithm>
#include <fstream>
#include <iterator>

namespace makeinstaller {

namespace {

std::uint32_t get32(const std::vector<std::uint8_t>& b, std::size_t at)
{
    return std::uint32_t(b[at]) << 24 | std::uint32_t(b[at + 1]) << 16 | std::uint32_t(b[at + 2]) << 8 | b[at + 3];
}

std::uint16_t get16(const std::vector<std::uint8_t>& b, std::size_t at)
{
    return static_cast<std::uint16_t>(b[at] << 8 | b[at + 1]);
}

void put32(std::vector<std::uint8_t>& b, std::size_t at, std::uint32_t value)
{
    for (int k = 0; k < 4; ++k)
        b[at + k] = static_cast<std::uint8_t>(value >> (24 - 8 * k));
}

void put16(std::vector<std::uint8_t>& b, std::size_t at, std::uint16_t value)
{
    b[at] = static_cast<std::uint8_t>(value >> 8);
    b[at + 1] = static_cast<std::uint8_t>(value);
}

std::size_t padded(std::size_t n)
{
    return (n + 127) / 128 * 128;
}

// CRC-16 of bytes 0 to 123, polynomial $1021, initial value 0.
std::uint16_t headerCrc(const std::vector<std::uint8_t>& b)
{
    std::uint16_t crc = 0;
    for (std::size_t i = 0; i < 124; ++i) {
        crc ^= static_cast<std::uint16_t>(b[i] << 8);
        for (int bit = 0; bit < 8; ++bit)
            crc = static_cast<std::uint16_t>(crc & 0x8000 ? crc << 1 ^ 0x1021 : crc << 1);
    }
    return crc;
}

} // namespace

bool MacFile::operator==(const MacFile& o) const
{
    return name == o.name && type == o.type && creator == o.creator && finderFlags == o.finderFlags
           && locationV == o.locationV && locationH == o.locationH && locked == o.locked && created == o.created
           && modified == o.modified && data == o.data && rsrc == o.rsrc;
}

MacFile readMacBinary(const std::vector<std::uint8_t>& b)
{
    if (b.size() < 128)
        throw Error("MacBinary: shorter than its 128-byte header");
    if (b[0] != 0 || b[74] != 0 || b[82] != 0)
        throw Error("MacBinary: bytes 0, 74 and 82 must be zero");
    if (b[1] < 1 || b[1] > 63)
        throw Error("MacBinary: name length " + std::to_string(b[1]) + " outside 1 to 63");
    if (get16(b, 124) != headerCrc(b))
        throw Error("MacBinary: the header CRC does not match (MacBinary I, or damaged)");

    std::size_t dataLength = get32(b, 83), rsrcLength = get32(b, 87);
    std::size_t dataAt = 128 + padded(get16(b, 120));
    std::size_t rsrcAt = dataAt + padded(dataLength);
    // Compared by subtraction so that a huge length cannot wrap the sum.
    if (dataAt > b.size() || dataLength > b.size() - dataAt || rsrcAt > b.size() || rsrcLength > b.size() - rsrcAt)
        throw Error("MacBinary: a fork runs past the end of the file");

    MacFile f;
    f.name.assign(reinterpret_cast<const char*>(&b[2]), b[1]);
    f.type = get32(b, 65);
    f.creator = get32(b, 69);
    f.finderFlags = static_cast<std::uint16_t>(b[73] << 8 | b[101]); // high byte at 73, low byte added by MacBinary II
    f.locationV = static_cast<std::int16_t>(get16(b, 75));
    f.locationH = static_cast<std::int16_t>(get16(b, 77));
    f.locked = b[81] & 1;
    f.created = get32(b, 91);
    f.modified = get32(b, 95);
    f.data.assign(b.begin() + dataAt, b.begin() + dataAt + dataLength);
    f.rsrc.assign(b.begin() + rsrcAt, b.begin() + rsrcAt + rsrcLength);
    return f;
}

std::vector<std::uint8_t> writeMacBinary(const MacFile& f)
{
    if (f.name.empty() || f.name.size() > 63)
        throw Error("MacBinary: name length " + std::to_string(f.name.size()) + " outside 1 to 63");
    std::vector<std::uint8_t> b(128 + padded(f.data.size()) + padded(f.rsrc.size()), 0);
    b[1] = static_cast<std::uint8_t>(f.name.size());
    std::copy(f.name.begin(), f.name.end(), b.begin() + 2);
    put32(b, 65, f.type);
    put32(b, 69, f.creator);
    b[73] = static_cast<std::uint8_t>(f.finderFlags >> 8);
    put16(b, 75, static_cast<std::uint16_t>(f.locationV));
    put16(b, 77, static_cast<std::uint16_t>(f.locationH));
    b[81] = f.locked;
    put32(b, 83, static_cast<std::uint32_t>(f.data.size()));
    put32(b, 87, static_cast<std::uint32_t>(f.rsrc.size()));
    put32(b, 91, f.created);
    put32(b, 95, f.modified);
    b[101] = static_cast<std::uint8_t>(f.finderFlags);
    b[122] = b[123] = 129; // written by and readable from MacBinary II
    put16(b, 124, headerCrc(b));
    std::copy(f.data.begin(), f.data.end(), b.begin() + 128);
    std::copy(f.rsrc.begin(), f.rsrc.end(), b.begin() + 128 + padded(f.data.size()));
    return b;
}

std::vector<std::uint8_t> readFileBytes(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
        throw Error(path + ": cannot open");
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void writeFileBytes(const std::string& path, const std::vector<std::uint8_t>& bytes)
{
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!out)
        throw Error(path + ": cannot write");
}

} // namespace makeinstaller
