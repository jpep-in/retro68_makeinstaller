/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * The version of a resource, and the search of a resource in a resource
 * fork: the part of the code resources of profile P2 that does not call the
 * Macintosh. It is compiled by Retro68 into those code resources, and by the
 * host compiler into the unit tests. Plain C that C++ also accepts.
 */
#ifndef RESOURCE_VERSION_H
#define RESOURCE_VERSION_H

/* Where a resource holds its version: four bytes as in a 'vers' resource,
   or, for a desk accessory, one of the resources its 'DRVR' owns. */
enum {
    kVersionAfterDriverName = 1, /* a 'DRVR': after its name, at the next even offset */
    kVersionInHeader = 2,        /* at offset 8, when the word at offset 6 is 8 */
    kVersionOwnedVers = 3,       /* an owned 'vers' resource */
    kVersionOwnedText = 4        /* text such as "1.4" at an offset of an owned resource */
};

/* Returned when the version cannot be read: the largest value, so that the
   Installer, which compares versions unsigned, keeps the target. */
#define kUnreadableVersion 0xFFFFFFFFUL

/* The most bytes of a resource that a version needs: a 'DRVR' header, the
   longest name, the pad byte and the version. */
#define kVersionBytes (18 + 256 + 1 + 4)

static inline unsigned long bigEndian(const unsigned char *p, int size)
{
    unsigned long value = 0;
    int k;
    for (k = 0; k < size; ++k)
        value = value << 8 | p[k];
    return value;
}

/* The version that the first SIZE bytes of a resource hold, or
   kUnreadableVersion. WHERE is one of the kVersion... values. */
static inline unsigned long resourceVersion(const unsigned char *data, long size, short where)
{
    long at;
    if (where == kVersionAfterDriverName) {
        /* The driver header is 18 bytes, followed by the name as a Pascal string. */
        if (size < 19)
            return kUnreadableVersion;
        at = (19 + data[18] + 1) & ~1L;
    } else if (where == kVersionInHeader) {
        /* As the code resources of AppleTalk 58 are laid out. */
        if (size < 8 || data[6] != 0 || data[7] != 8)
            return kUnreadableVersion;
        at = 8;
    } else {
        return kUnreadableVersion;
    }
    if (size < at + 4)
        return kUnreadableVersion;
    return bigEndian(data + at, 4);
}

/* The most bytes that a version written as text takes: "99.9.9b99" and the
   character after it. */
#define kTextVersionBytes 10

static inline int isDigit(unsigned char c)
{
    return c >= '0' && c <= '9';
}

/* The version written as text at the start of the SIZE bytes of TEXT, as
   'vers' holds it, or kUnreadableVersion: a major revision of one or two
   digits, a dot, one digit, optionally a dot and one digit, optionally a
   stage d, a or b with one or two digits; then no digit nor dot followed by
   a digit, so that "1.10" or "1.4.1.2" are not taken for less. */
static inline unsigned long textVersion(const unsigned char *text, long size)
{
    unsigned long major, minor, fix = 0, stage = 0x80, release = 0;
    long at = 0;
#define TEXT_AT(k) ((k) < size ? text[k] : 0)
    if (!isDigit(TEXT_AT(0)))
        return kUnreadableVersion;
    major = TEXT_AT(0) - '0';
    at = 1;
    if (isDigit(TEXT_AT(1))) {
        major = major << 4 | (TEXT_AT(1) - '0');
        at = 2;
    }
    if (TEXT_AT(at) != '.' || !isDigit(TEXT_AT(at + 1)))
        return kUnreadableVersion;
    minor = TEXT_AT(at + 1) - '0';
    at += 2;
    if (TEXT_AT(at) == '.' && isDigit(TEXT_AT(at + 1))) {
        fix = TEXT_AT(at + 1) - '0';
        at += 2;
    }
    if ((TEXT_AT(at) == 'd' || TEXT_AT(at) == 'a' || TEXT_AT(at) == 'b') && isDigit(TEXT_AT(at + 1))) {
        stage = TEXT_AT(at) == 'd' ? 0x20 : TEXT_AT(at) == 'a' ? 0x40 : 0x60;
        release = TEXT_AT(at + 1) - '0';
        at += 2;
        if (isDigit(TEXT_AT(at))) {
            release = release << 4 | (TEXT_AT(at) - '0');
            ++at;
        }
    }
    if (isDigit(TEXT_AT(at)) || (TEXT_AT(at) == '.' && isDigit(TEXT_AT(at + 1))))
        return kUnreadableVersion;
#undef TEXT_AT
    return major << 24 | minor << 20 | fix << 16 | stage << 8 | release;
}

/* The version that an owned resource holds, from the bytes at OFFSET on:
   WHERE is kVersionOwnedVers or kVersionOwnedText. */
static inline unsigned long ownedVersion(const unsigned char *data, long size, short where)
{
    if (where == kVersionOwnedVers)
        return size < 4 ? kUnreadableVersion : bigEndian(data, 4);
    if (where == kVersionOwnedText)
        return textVersion(data, size);
    return kUnreadableVersion;
}

/* The first of the 32 IDs of the resources that 'DRVR' ID owns, for an ID
   from 0 to 63 (Inside Macintosh I-109), or 0 for another ID. */
static inline short firstDriverOwnedID(short id)
{
    return id >= 0 && id <= 63 ? (short)(0xC000 | id << 5) : 0;
}

/* Reads COUNT bytes at POSITION of a resource fork into BUFFER; returns 0
   on success. */
typedef short (*ReadFork)(void *context, long position, void *buffer, long count);

/* A resource found in a fork. */
typedef struct {
    short id;
    unsigned char name[256];  /* Pascal string, empty without a name */
    long dataPosition;        /* of its data, in the fork */
    long dataSize;
} ForkResource;

/* Pascal strings compared byte for byte: resource names are compared so by
   the Resource Manager too. */
static inline int sameName(const unsigned char *a, const unsigned char *b)
{
    int k;
    for (k = 0; k <= a[0]; ++k)
        if (a[k] != b[k])
            return 0;
    return 1;
}

/* Looks for the resource of type TYPE whose ID is ID, or, when NAME is not
   null, whose name is NAME. Returns 1 when found, filling FOUND, 0 when the
   fork holds no such resource, and -1 when the fork cannot be read. */
static inline short findForkResource(ReadFork read, void *context, unsigned long type, short id,
                                     const unsigned char *name, ForkResource *found)
{
    unsigned char header[16], map[28], entry[12], length[4];
    long mapAt, typesAt, namesAt, refsAt;
    long types, refs, k, r;

    if (read(context, 0, header, 16))
        return -1;
    mapAt = (long)bigEndian(header + 4, 4);
    if (read(context, mapAt, map, 28))
        return -1;
    typesAt = mapAt + (long)bigEndian(map + 24, 2);
    namesAt = mapAt + (long)bigEndian(map + 26, 2);
    if (read(context, typesAt, length, 2))
        return -1;
    types = (long)bigEndian(length, 2) + 1; /* the count is stored minus one */
    if (types > 0x7FFF)
        types = 0; /* an empty fork stores -1 */
    for (k = 0; k < types; ++k) {
        if (read(context, typesAt + 2 + 8 * k, entry, 8))
            return -1;
        if (bigEndian(entry, 4) != type)
            continue;
        refs = (long)bigEndian(entry + 4, 2) + 1;
        refsAt = typesAt + (long)bigEndian(entry + 6, 2);
        for (r = 0; r < refs; ++r) {
            unsigned long nameAt;
            if (read(context, refsAt + 12 * r, entry, 12))
                return -1;
            found->id = (short)bigEndian(entry, 2);
            found->name[0] = 0;
            nameAt = bigEndian(entry + 2, 2);
            if (nameAt != 0xFFFF
                && (read(context, namesAt + (long)nameAt, found->name, 1)
                    || read(context, namesAt + (long)nameAt + 1, found->name + 1, found->name[0])))
                return -1;
            if (name ? !sameName(name, found->name) : found->id != id)
                continue;
            found->dataPosition = (long)bigEndian(header, 4) + (long)bigEndian(entry + 5, 3);
            if (read(context, found->dataPosition, length, 4))
                return -1;
            found->dataPosition += 4;
            found->dataSize = (long)bigEndian(length, 4);
            return 1;
        }
        return 0;
    }
    return 0;
}

#endif
