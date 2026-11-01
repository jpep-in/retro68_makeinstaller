/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Code resources ('infn') of the scripts of profile P2, for the Apple
 * Installer 4.x: two version functions ('invc') and a rule function
 * ('inrf'). Each entry point is linked alone by Retro68 into flat code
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
