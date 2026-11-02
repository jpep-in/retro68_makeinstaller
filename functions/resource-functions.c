/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Code resources ('infn') of the scripts of profile P2, for the Apple
 * Installer 4.x: version functions ('invc') and rule functions ('inrf'),
 * for the resources of the System file and for desk accessories. Each
 * entry point is linked alone by Retro68 into flat code
 * (-Wl,--mac-flat, -Wl,-e<entry>); InstallerScript holds them and writes
 * them into the scripts.
 *
 * -mpcrel makes every reference to code or constant data relative to the
 * PC: the code runs wherever the Installer loads it. -ffixed-d2 keeps D2
 * free across the Installer's callback, which Apple's C compiler lets change
 * D2. Interfaces from the Installer 4.0.3 Technical Guide and its SDK: the
 * Installer calls these functions in C, with a pointer to a parameter
 * block, and reads the result in D0.
 */
#include <Files.h>

#include "resource-version.h"

/* The Installer's callback, which a version function calls to read the
   target resource. */
typedef struct {
    long selector;
    long result;
    long params[12];
} CallBackParams;
typedef long (*CallBack)(CallBackParams *);

enum { kSetTargetDataPos = 23, kGetTargetDataEOF = 25, kReadTargetData = 34 };

typedef struct {
    CallBack callBack;
} VersionParams;

typedef struct {
    CallBack callBack;
    short targetVRefNum;
    long targetFolderDirID;
    short systemVRefNum;
    long systemBlessedDirID;
    long refCon; /* the question, one of kQuestion... */
} RuleParams;

static short callInstaller(CallBack callBack, long selector, long first, long second)
{
    CallBackParams p;
    p.selector = selector;
    p.result = 0;
    p.params[0] = first;
    p.params[1] = second;
    callBack(&p);
    return (short)p.result;
}

/* The version of the target resource, which the Installer gives through
   its callback; Resource Manager calls are to be avoided there. */
static unsigned long targetVersion(const VersionParams *pb, short where)
{
    unsigned char data[kVersionBytes];
    long size = 0;
    if (callInstaller(pb->callBack, kGetTargetDataEOF, (long)&size, 0) != noErr)
        return kUnreadableVersion;
    if (size > kVersionBytes)
        size = kVersionBytes;
    if (callInstaller(pb->callBack, kSetTargetDataPos, fsFromStart, 0) != noErr
        || callInstaller(pb->callBack, kReadTargetData, (long)&size, (long)data) != noErr)
        return kUnreadableVersion;
    return resourceVersion(data, size, where);
}

unsigned long driverVersion(const VersionParams *pb)
{
    return targetVersion(pb, kVersionAfterDriverName);
}

unsigned long headerVersion(const VersionParams *pb)
{
    return targetVersion(pb, kVersionInHeader);
}

/* What a copy of checkResource tests, in the System file of the target disk.
   InstallerScript writes one copy of the code per resource of the kit, finds
   this block by its signature and fills it; volatile keeps the compiler
   from using the values it shows here. */
typedef struct {
    unsigned long signature;
    unsigned long type;
    short id;
    short where;           /* kVersion... */
    short byName;          /* the installed resource is the one of this name, whatever its ID */
    unsigned long version; /* of the source resource */
    unsigned char name[256];
} ResourceCheck;

static const volatile ResourceCheck kCheck = {0x4D497263 /* 'MIrc' */, 0, 0, 0, 0, 0, {0}};

/* Questions, in the refCon of each 'inrf' that names a copy. */
enum {
    kQuestionTaken = 1,      /* the ID holds a resource of another name */
    kQuestionUnreadable = 2, /* the installed resource is there, its version cannot be read */
    kQuestionNewer = 3,      /* its version is newer than the source's */
    kQuestionUpToDate = 4    /* its version is the source's or newer */
};

static short readFork(void *context, long position, void *buffer, long count)
{
    ParamBlockRec p;
    if (count == 0)
        return 0;
    p.ioParam.ioCompletion = 0;
    p.ioParam.ioRefNum = *(short *)context;
    p.ioParam.ioBuffer = (Ptr)buffer;
    p.ioParam.ioReqCount = count;
    p.ioParam.ioPosMode = fsFromStart;
    p.ioParam.ioPosOffset = position;
    return PBReadSync(&p) != noErr || p.ioParam.ioActCount != count;
}

/* Opens, read-only, the resource fork of the System file of the volume's
   System Folder: the file that "special-macs:System" names. The File Manager
   reads it without touching the Resource Manager's open files, the active
   System among them. Returns 1 when open, 0 when there is no such file, -1
   on error. */
static short openSystem(short vRefNum, short *refNum)
{
    unsigned char name[] = {6, 'S', 'y', 's', 't', 'e', 'm'};
    HParamBlockRec p;
    OSErr err;
    long folder;

    p.volumeParam.ioCompletion = 0;
    p.volumeParam.ioNamePtr = 0;
    p.volumeParam.ioVRefNum = vRefNum;
    p.volumeParam.ioVolIndex = 0;
    if (PBHGetVInfoSync(&p) != noErr)
        return -1;
    folder = p.volumeParam.ioVFndrInfo[0]; /* the blessed folder, 0 without one */
    if (folder == 0)
        return 0;
    p.ioParam.ioCompletion = 0;
    p.ioParam.ioNamePtr = name;
    p.ioParam.ioVRefNum = vRefNum;
    p.ioParam.ioPermssn = fsRdPerm;
    p.ioParam.ioMisc = 0;
    p.fileParam.ioDirID = folder;
    err = PBHOpenRFSync(&p);
    if (err == fnfErr)
        return 0;
    if (err != noErr)
        return -1;
    *refNum = p.ioParam.ioRefNum;
    return 1;
}

long checkResource(const RuleParams *pb)
{
    ResourceCheck check;
    ForkResource atID, installed;
    unsigned char data[kVersionBytes];
    unsigned long version = kUnreadableVersion;
    short refNum, open, foundAtID = 0, found = 0;
    unsigned int k;

    for (k = 0; k < sizeof check; ++k)
        ((unsigned char *)&check)[k] = ((const volatile unsigned char *)&kCheck)[k];

    open = openSystem(pb->targetVRefNum, &refNum);
    if (open > 0) {
        foundAtID = findForkResource(readFork, &refNum, check.type, check.id, 0, &atID);
        if (check.byName) {
            found = findForkResource(readFork, &refNum, check.type, 0, check.name, &installed);
        } else if (foundAtID == 1 && sameName(check.name, atID.name)) {
            found = 1;
            installed = atID;
        } else {
            found = foundAtID < 0 ? -1 : 0;
        }
        if (found == 1) {
            long size = installed.dataSize < kVersionBytes ? installed.dataSize : kVersionBytes;
            if (readFork(&refNum, installed.dataPosition, data, size) == 0)
                version = resourceVersion(data, size, check.where);
        }
        {
            ParamBlockRec p;
            p.ioParam.ioCompletion = 0;
            p.ioParam.ioRefNum = refNum;
            PBCloseSync(&p);
        }
    }

    switch (pb->refCon) {
    case kQuestionTaken:
        return foundAtID == 1 && !sameName(check.name, atID.name);
    case kQuestionUnreadable:
        return open < 0 || foundAtID < 0 || found < 0 || (found == 1 && version == kUnreadableVersion);
    case kQuestionNewer:
        return found == 1 && version != kUnreadableVersion && version > check.version;
    case kQuestionUpToDate:
        return found == 1 && version != kUnreadableVersion && version >= check.version;
    }
    return 0;
}

/* What a copy of deskAccessoryVersion or checkDeskAccessory looks for: a
   desk accessory, as its 'DRVR' of this name, and where one of the resources
   it owns holds its version. InstallerScript fills one block per desk
   accessory, in both codes. */
typedef struct {
    unsigned long signature;
    unsigned long version;   /* of the source */
    unsigned long ownedType; /* type of the owned resource that holds the version */
    short ownedIndex;        /* its ID less the first ID the 'DRVR' owns, 0 to 31 */
    short offset;            /* where the version starts in it */
    short where;             /* kVersionOwnedVers, kVersionOwnedText, or 0 when there is none */
    unsigned char name[256]; /* of the 'DRVR' */
    unsigned char file[32];  /* the desk accessory file, in the Apple Menu Items folder of System 7 */
} DeskAccessoryCheck;

static const volatile DeskAccessoryCheck kDeskAccessory = {0x4D496461 /* 'MIda' */, 0, 0, 0, 0, 0, {0}, {0}};

static void copyDeskAccessoryCheck(DeskAccessoryCheck *check)
{
    unsigned int k;
    for (k = 0; k < sizeof *check; ++k)
        ((unsigned char *)check)[k] = ((const volatile unsigned char *)&kDeskAccessory)[k];
}

static void closeFork(short refNum)
{
    ParamBlockRec p;
    p.ioParam.ioCompletion = 0;
    p.ioParam.ioRefNum = refNum;
    PBCloseSync(&p);
}

/* The version of the desk accessory in the open resource fork REFNUM. Sets
   *FOUND to 1 when the fork holds its 'DRVR', 0 when not, -1 when the fork
   cannot be read. */
static unsigned long deskAccessoryVersionIn(short refNum, const DeskAccessoryCheck *check, short *found)
{
    ForkResource driver, owned;
    unsigned char data[kTextVersionBytes];
    short first, has;
    long size;

    *found = findForkResource(readFork, &refNum, 0x44525652 /* 'DRVR' */, 0, check->name, &driver);
    if (*found != 1 || check->where == 0)
        return kUnreadableVersion;
    first = firstDriverOwnedID(driver.id);
    if (first == 0)
        return kUnreadableVersion;
    has = findForkResource(readFork, &refNum, check->ownedType, (short)(first + check->ownedIndex), 0, &owned);
    if (has < 0)
        *found = -1;
    if (has != 1 || owned.dataSize <= check->offset)
        return kUnreadableVersion;
    size = owned.dataSize - check->offset;
    if (size > kTextVersionBytes)
        size = kTextVersionBytes;
    if (readFork(&refNum, owned.dataPosition + check->offset, data, size))
        return kUnreadableVersion;
    return ownedVersion(data, size, check->where);
}

/* The 'invc' of a desk accessory, for its file atom (System 7) and its
   resource atom (System 6): the Installer makes the target file the current
   resource file. That file is read through a path of its own, opened
   read-only, without the Resource Manager. */
unsigned long deskAccessoryVersion(const VersionParams *pb)
{
    DeskAccessoryCheck check;
    FCBPBRec fcb;
    HParamBlockRec p;
    unsigned char name[64];
    unsigned long version;
    short found;

    (void)pb;
    copyDeskAccessoryCheck(&check);
    fcb.ioCompletion = 0;
    fcb.ioNamePtr = name;
    fcb.ioVRefNum = 0;
    fcb.ioRefNum = LMGetCurMap();
    fcb.ioFCBIndx = 0;
    if (PBGetFCBInfoSync(&fcb) != noErr)
        return kUnreadableVersion;
    p.ioParam.ioCompletion = 0;
    p.ioParam.ioNamePtr = name;
    p.ioParam.ioVRefNum = fcb.ioFCBVRefNum;
    p.ioParam.ioPermssn = fsRdPerm;
    p.ioParam.ioMisc = 0;
    p.fileParam.ioDirID = fcb.ioFCBParID;
    if (PBHOpenRFSync(&p) != noErr)
        return kUnreadableVersion;
    version = deskAccessoryVersionIn(p.ioParam.ioRefNum, &check, &found);
    closeFork(p.ioParam.ioRefNum);
    return version;
}

/* The name that the 'fld#' resource of the open System file REFNUM gives to
   folders of TYPE, as the Installer names the special folders of a target
   with System 7; NAME holds 32 bytes. Returns 1 when found. */
static short folderName(short refNum, unsigned long type, unsigned char *name)
{
    ForkResource list;
    unsigned char entry[8];
    long at;

    if (findForkResource(readFork, &refNum, 0x666C6423 /* 'fld#' */, 0, 0, &list) != 1)
        return 0;
    /* Entries: type, version word, length word, name, padded to an even length. */
    for (at = 0; at + 8 <= list.dataSize;) {
        if (readFork(&refNum, list.dataPosition + at, entry, 8) || entry[6] != 0 || at + 8 + entry[7] > list.dataSize)
            return 0;
        if (bigEndian(entry, 4) == type) {
            if (entry[7] > 31)
                return 0;
            name[0] = entry[7];
            return readFork(&refNum, list.dataPosition + at + 8, name + 1, entry[7]) == 0;
        }
        at += (8 + entry[7] + 1) & ~1L;
    }
    return 0;
}

/* Opens, read-only, the resource fork of the desk accessory file in the
   Apple Menu Items folder of the System Folder FOLDER. Returns 1 when open,
   0 when there is no such file, -1 on error. */
static short openMenuItem(short system, short vRefNum, long folder, const unsigned char *file, short *refNum)
{
    unsigned char name[32];
    CInfoPBRec info;
    HParamBlockRec p;
    OSErr err;

    if (!folderName(system, 0x616D6E75 /* 'amnu' */, name))
        return 0;
    info.dirInfo.ioCompletion = 0;
    info.dirInfo.ioNamePtr = name;
    info.dirInfo.ioVRefNum = vRefNum;
    info.dirInfo.ioFDirIndex = 0;
    info.dirInfo.ioDrDirID = folder;
    err = PBGetCatInfoSync(&info);
    if (err == fnfErr)
        return 0;
    if (err != noErr || !(info.dirInfo.ioFlAttrib & 0x10))
        return -1;
    p.ioParam.ioCompletion = 0;
    p.ioParam.ioNamePtr = (StringPtr)file;
    p.ioParam.ioVRefNum = vRefNum;
    p.ioParam.ioPermssn = fsRdPerm;
    p.ioParam.ioMisc = 0;
    p.fileParam.ioDirID = info.dirInfo.ioDrDirID;
    err = PBHOpenRFSync(&p);
    if (err == fnfErr)
        return 0;
    if (err != noErr)
        return -1;
    *refNum = p.ioParam.ioRefNum;
    return 1;
}

/* Questions about a desk accessory, in the refCon of each 'inrf'. */
enum {
    kQuestionDeskAccessoryUnreadable = 1, /* it is there, its version cannot be read */
    kQuestionDeskAccessoryNewer = 2,      /* its version is newer than the source's */
    kQuestionDeskAccessoryUpToDate = 3    /* its version is the source's or newer */
};

/* The rule function of a desk accessory. It looks where the Installer puts
   it on the target disk: in the System file before System 7, in the Apple
   Menu Items folder from System 7 on, as the System's 'vers' 1 tells. */
long checkDeskAccessory(const RuleParams *pb)
{
    DeskAccessoryCheck check;
    ForkResource systemVersion;
    HParamBlockRec volume;
    unsigned char data[4];
    unsigned long version = kUnreadableVersion;
    short system, refNum, open, found = 0, has;

    copyDeskAccessoryCheck(&check);
    open = openSystem(pb->targetVRefNum, &system);
    if (open > 0) {
        has = findForkResource(readFork, &system, 0x76657273 /* 'vers' */, 1, 0, &systemVersion);
        if (has == 1 && systemVersion.dataSize >= 4 && readFork(&system, systemVersion.dataPosition, data, 4) == 0
            && bigEndian(data, 4) >= 0x07000000UL) {
            volume.volumeParam.ioCompletion = 0;
            volume.volumeParam.ioNamePtr = 0;
            volume.volumeParam.ioVRefNum = pb->targetVRefNum;
            volume.volumeParam.ioVolIndex = 0;
            open = PBHGetVInfoSync(&volume) != noErr
                       ? -1
                       : openMenuItem(system, pb->targetVRefNum, volume.volumeParam.ioVFndrInfo[0], check.file, &refNum);
            if (open > 0) {
                version = deskAccessoryVersionIn(refNum, &check, &found);
                closeFork(refNum);
                if (found == 0)
                    found = 1; /* a file of that name without the desk accessory: its version cannot be read */
            }
        } else if (has < 0) {
            open = -1;
        } else {
            version = deskAccessoryVersionIn(system, &check, &found);
        }
        closeFork(system);
    }

    switch (pb->refCon) {
    case kQuestionDeskAccessoryUnreadable:
        return open < 0 || found < 0 || (found == 1 && version == kUnreadableVersion);
    case kQuestionDeskAccessoryNewer:
        return found == 1 && version != kUnreadableVersion && version > check.version;
    case kQuestionDeskAccessoryUpToDate:
        return found == 1 && version != kUnreadableVersion && version >= check.version;
    }
    return 0;
}
