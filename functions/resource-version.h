/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * The version of a resource, and the search of a resource in a resource
 * fork: the part of the code resources of profile P2 that does not call the
 * Macintosh. It is compiled by Retro68 into those code resources, and by the
 * host compiler into the unit tests. Plain C that C++ also accepts.
 */
#ifndef RESOURCE_VERSION_H
#define RESOURCE_VERSION_H

/* Where a resource holds its version: four bytes as in a 'vers' resource. */
enum {
    kVersionAfterDriverName = 1, /* a 'DRVR': after its name, at the next even offset */
    kVersionInHeader = 2         /* at offset 8, when the word at offset 6 is 8 */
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
