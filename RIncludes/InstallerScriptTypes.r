/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Rez types of the Apple Installer script resources that InstallerScript
 * writes. Layouts from the Installer 3.4 Scripting Guide and the Installer
 * 4.0.3 Technical Guide; tests/check-templates.py checks that they compile
 * to the same bytes as the resources of Apple's scripts.
 *
 * Flag words list their bits as named values: write them joined by '|'.
 */
#ifndef INSTALLER_SCRIPT_TYPES_R
#define INSTALLER_SCRIPT_TYPES_R

/* A Pascal string padded with a zero byte to an even length. */
#define EVEN_PSTRING pstring; align word

#define FILE_SPEC_FLAGS unsigned hex integer searchForFile = 0x8000, typeCrMustMatch = 0x4000

#define OPCODE_FLAGS deleteWhenRemoving = 0x8000, deleteWhenInstalling = 0x4000, copy = 0x2000

/* Source file spec, or a target file spec in 3.x scripts. */
type 'infs' {
    literal longint;            /* file type */
    literal longint;            /* creator */
    unsigned longint;           /* creation date, raw HFS seconds */
    FILE_SPEC_FLAGS;
    EVEN_PSTRING;               /* full path, from the volume name */
};

/* Target file spec, 4.x. */
type 'intf' {
    switch {
    case format0:
        key integer = 0;
        FILE_SPEC_FLAGS;
        literal longint;        /* file type */
        literal longint;        /* creator */
        integer;                /* 'insp' search procedure, 0 for none */
        EVEN_PSTRING;           /* ":name", "special-xxxx:name" or "folder-user:name" */
    case format1:
        key integer = 1;
        FILE_SPEC_FLAGS;
        literal longint;
        literal longint;
        unsigned hex integer;   /* Finder flags of the file created */
        unsigned longint;       /* its creation date */
        unsigned longint;       /* its modification date */
        integer;
        EVEN_PSTRING;
    };
};

/* File atom. */
type 'infa' {
    switch {
    case format0:
        key integer = 0;
        unsigned hex integer OPCODE_FLAGS, leaveAloneIfNewer = 0x0010, keepExisting = 0x0008,
            copyIfUpdate = 0x0004, rsrcFork = 0x0002, dataFork = 0x0001;
        integer;                /* target file spec */
        integer;                /* source file spec */
        unsigned longint;       /* size */
        EVEN_PSTRING;           /* description */
    case format1:
        key integer = 1;
        unsigned hex integer OPCODE_FLAGS, ignoreLockedFile = 0x0200, setFileLocked = 0x0100,
            useVersProcToCompare = 0x0080, srcNeedNotExist = 0x0040, rsrcForkInDataFork = 0x0020,
            leaveAloneIfNewer = 0x0010, keepExisting = 0x0008, copyIfUpdate = 0x0004,
            rsrcFork = 0x0002, dataFork = 0x0001;
        unsigned longint;       /* size */
        unsigned hex integer;   /* Finder flags */
        integer;                /* target file spec */
        integer = $$countof(sources);
        array sources {
            integer;            /* source file spec */
            unsigned longint;   /* data fork size */
            unsigned longint;   /* resource fork size */
        };
        unsigned hex longint;   /* version of the source, as in 'vers' */
        integer;                /* 'invc', 0 to compare the target's 'vers' 1 */
        integer;                /* 'inex' atom extender, 0 for none */
        EVEN_PSTRING;           /* description */
    };
};

/* Resource atom, 4.x. */
type 'inra' {
    switch {
    case format1:
        key integer = 1;
        unsigned hex integer OPCODE_FLAGS, leaveAloneIfNewer = 0x0080, tgtRequired = 0x0040,
            keepExisting = 0x0020, copyIfUpdate = 0x0010, ignoreProtection = 0x0008,
            srcNeedNotExist = 0x0004, byID = 0x0002, nameMustMatch = 0x0001;
        unsigned longint;       /* size, with the resources it owns */
        integer;                /* target file spec */
        literal longint;        /* target resource type */
        integer;                /* target resource ID */
        unsigned hex integer;   /* target resource attributes */
        EVEN_PSTRING;           /* target resource name, empty for the source's */
        integer = $$countof(pieces);
        array pieces {
            integer;            /* source file spec */
            literal longint;    /* source resource type */
            integer;            /* source resource ID */
            unsigned longint;   /* its size in the target */
            EVEN_PSTRING;       /* source resource name */
        };
        unsigned hex longint;   /* version of the source, as in 'vers' */
        integer;                /* 'invc', 0 to take the target's version as 0 */
        integer;                /* 'inex' atom extender, 0 for none */
        EVEN_PSTRING;           /* description */
    };
};

/* Version function: the code resource that gives the version of a target
   file or resource. */
type 'invc' {
    integer = 0;                /* format */
    unsigned hex integer = 0;   /* flags, reserved */
    literal longint;            /* code resource type */
    integer;                    /* code resource ID */
    longint;                    /* free memory it needs, 0 to share the Installer's */
    EVEN_PSTRING;               /* summary, never shown */
};

/* Rule function, called by checkRuleFunction. */
type 'inrf' {
    integer = 0;                /* format */
    unsigned hex integer = 0;   /* flags, reserved */
    literal longint;            /* code resource type */
    integer;                    /* code resource ID */
    longint;                    /* refCon, passed to the function */
    longint;                    /* free memory it needs */
    EVEN_PSTRING;               /* summary, never shown */
};

/* Package. */
type 'inpk' {
    integer = 0;                /* format */
    unsigned hex integer showsOnCustom = 0x8000, removable = 0x4000, dontForceRestart = 0x2000;
    integer;                    /* 'inpc' or 'icmt', 0 for none */
    unsigned longint;           /* size */
    EVEN_PSTRING;               /* name */
    integer = $$countof(parts);
    array parts {
        literal longint;        /* 'inpk' or an atom type */
        integer;
    };
};

/* Package comment. */
type 'icmt' {
    unsigned longint;           /* date */
    unsigned hex longint;       /* version, as in 'vers' */
    integer;                    /* icon */
    EVEN_PSTRING;               /* text */
};

/* Package comment of Installer 4, shown by the info button of Custom Install. */
type 'inpc' {
    switch {
    case format1:
        key integer = 1;
        unsigned longint;       /* date, 0 for none */
        unsigned hex longint;   /* version, as in 'vers', 0 for none */
        unsigned longint;       /* memory needed, in bytes, 0 for none */
        integer;                /* icon family ('ICN#', 'icl4', 'icl8', 'ICON'), 1024 or more; 0 for none */
        integer;                /* 'TEXT' of the comment */
    };
};

/* Rule: its clauses run in order and the first false one stops it. */
type 'inrl' {
    integer = 0;                /* format */
    unsigned hex integer;       /* flags, none defined */
    integer = $$countof(clauses);
    array clauses {
        switch {
        case alwaysFalse:
            key integer = -2;
        case alwaysTrue:
            key integer = -1;
        case checkGestalt:
            key integer = 1;
            literal longint;    /* selector */
            integer = $$countof(gestaltValues);
            array gestaltValues { longint; };
        case checkMinMemory:
            key integer = 2;
            longint;            /* megabytes */
        case checkFileDataForkExists:
            key integer = 3;
            integer;            /* file spec */
        case checkFileRsrcForkExists:
            key integer = 4;
            integer;
        case checkFileContainsRsrcByID:
            key integer = 5;
            integer;
            literal longint;    /* resource type */
            integer;            /* resource ID */
        case checkFileContainsRsrcByName:
            key integer = 6;
            integer;
            literal longint;
            EVEN_PSTRING;       /* resource name */
        case checkFileVersion:
            key integer = 7;
            integer;
            unsigned hex longint;   /* true if the file's 'vers' 1 is at least this */
        case checkFileCountryCode:
            key integer = 8;
            integer;
            integer;            /* region code */
        case checkTgtVolSize:
            key integer = 9;
            longint;            /* minimum */
            longint;            /* maximum */
        case checkUserFunction:
            key integer = 10;
            literal longint;    /* code resource type */
            integer;            /* code resource ID */
            longint;            /* refCon */
        case checkAllAssertions:
            key integer = 11;
            integer = $$countof(allAssertions);
            array allAssertions { integer; };
        case checkAnyAssertion:
            key integer = 12;
            integer = $$countof(anyAssertion);
            array anyAssertion { integer; };
        case checkMoreThanOneAssertion:
            key integer = 13;
            integer = $$countof(moreThanOneAssertion);
            array moreThanOneAssertion { integer; };
        case addUserDescription:
            key integer = 14;
            EVEN_PSTRING;       /* text of the Easy Install screen */
        case addPackages:
            key integer = 15;
            integer = $$countof(packages);
            array packages { integer; };
        case addAssertion:
            key integer = 16;
            integer = $$countof(assertions);
            array assertions { integer; };
        case reportVolError:
            key integer = 17;
            EVEN_PSTRING;
        case reportSysError:
            key integer = 18;
            EVEN_PSTRING;
        case addAuditRec:
            key integer = 19;
            integer;            /* file spec */
            literal longint;    /* selector */
            unsigned longint;   /* value */
        case checkAuditRec:
            key integer = 20;
            integer;
            literal longint;
            unsigned longint;
        case checkAnyAuditRec:
            key integer = 21;
            integer;
            literal longint;
            integer = $$countof(auditValues);
            array auditValues { longint; };
        case addCustomItems:
            key integer = 22;
            integer = $$countof(customItems);
            array customItems { integer; };
        case checkAllNonAssertions:
            key integer = 23;
            integer = $$countof(allNonAssertions);
            array allNonAssertions { integer; };
        case checkAnyNonAssertion:
            key integer = 24;
            integer = $$countof(anyNonAssertion);
            array anyNonAssertion { integer; };
        case clearAssertions:
            key integer = 25;
            integer = $$countof(clearedAssertions);
            array clearedAssertions { integer; };
        case checkRuleFunction:
            key integer = 26;
            integer;            /* 'inrf' */
        case checkGestaltAttributes:
            key integer = 27;
            literal longint;    /* selector */
            unsigned hex longint;   /* bits that must be set */
        };
    };
};

/* Rule framework: 765 runs first, 766 lists the Custom Install packages,
   any other ID runs for Easy Install. */
type 'infr' {
    integer = 0;                /* format */
    integer = $$countof(ruleSets);
    array ruleSets {
        unsigned hex integer pickFirst = 0, pickAll = 0x8000;
        integer = $$countof(rules);
        array rules { integer; };
    };
};

#endif
