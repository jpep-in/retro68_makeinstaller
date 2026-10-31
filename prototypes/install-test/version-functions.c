/* SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Test functions for the Apple Installer 4.x, each linked as a flat code
 * resource ('infn') of the script. The interfaces follow the Installer 4.0.3
 * Technical Guide: the Installer calls them as C functions, with a pointer to
 * a parameter block, and reads the result in D0.
 *
 * The code uses no global and no literal in a data section: it runs where
 * the Installer loads it, without relocation.
 */
#include <Files.h>
#include <Memory.h>
#include <Resources.h>

/* Version returned when the target version cannot be read: the largest
   value, so that leaveAloneIfNewer keeps the target. The Technical Guide asks
   for 0, which makes the Installer replace the target. */
#define kUnreadableVersion 0xFFFFFFFFUL

/* Parameter block of a rule function (Technical Guide, checkRuleFunction). */
typedef struct {
    void *callBack;
    short targetVRefNum;
    long targetFolderDirID;
    short systemVRefNum;
    long systemBlessedDirID;
    long refCon;
} RuleFunctionParams;

/* 'invc' function: version of the target file, read from its 'Mvrs' 128
   resource (four bytes, as in 'vers'). The Installer has made the target
   file the current resource file. */
unsigned long target_version(void *params)
{
    Handle h;

    (void)params;
    h = Get1Resource('Mvrs', 128);
    if (h == NULL || GetHandleSize(h) < 4)
        return kUnreadableVersion;
    return *(unsigned long *)*h;
}

/* Rule function: TRUE (1) when the target volume holds a "Payload" file at
   its root whose 'Mvrs' 128 resource cannot be read; FALSE (0) when the file
   is absent or its version can be read. */
long payload_unreadable(RuleFunctionParams *params)
{
    unsigned long name[2];
    short saved = CurResFile();
    short ref;
    Handle h;
    long result;

    name[0] = 0x07506179UL; /* Pascal string "Payload", built in registers */
    name[1] = 0x6C6F6164UL;
    ref = OpenRFPerm((ConstStr255Param)name, params->targetVRefNum, fsRdPerm);
    if (ref == -1)
        return ResError() == fnfErr ? 0 : 1;
    UseResFile(ref);
    h = Get1Resource('Mvrs', 128);
    result = (h == NULL || GetHandleSize(h) < 4) ? 1 : 0;
    CloseResFile(ref);
    UseResFile(saved);
    return result;
}
