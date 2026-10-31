// SPDX-License-Identifier: GPL-3.0-or-later
// InstallerScript KIT.yaml -o SCRIPT.bin [--rez SCRIPT.r]
// Writes the Installer script of a kit: its Rez source (beside the script,
// unless --rez says where), then the script compiled by Rez with
// InstallerScriptTypes.r, in MacBinary. Exit codes: 0 success, 1 Rez
// failed, 3 invalid input.
#include "error.h"
#include "kit.h"
#include "macbinary.h"
#include "macroman.h"
#include "script.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <spawn.h>
#include <sys/wait.h>

extern char** environ;

using namespace makeinstaller;

namespace {

// Runs a program without a shell, so that paths need no quoting; returns
// its exit status.
int run(const std::vector<std::string>& args)
{
    std::vector<char*> argv;
    for (const std::string& a : args)
        argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    pid_t pid;
    if (posix_spawn(&pid, argv[0], nullptr, nullptr, argv.data(), environ) != 0)
        throw Error("cannot run " + args[0]);
    int status = 0;
    if (waitpid(pid, &status, 0) < 0)
        throw Error("cannot wait for " + args[0]);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

int usage()
{
    std::cerr << "usage: InstallerScript KIT.yaml -o SCRIPT.bin [--rez SCRIPT.r]\n";
    return 3;
}

} // namespace

int main(int argc, char** argv)
{
    std::string kitPath, output, rezPath;
    for (int k = 1; k < argc; ++k) {
        const std::string arg = argv[k];
        if ((arg == "-o" || arg == "--rez") && k + 1 < argc)
            (arg == "-o" ? output : rezPath) = argv[++k];
        else if (kitPath.empty() && !arg.empty() && arg[0] != '-')
            kitPath = arg;
        else
            return usage();
    }
    if (kitPath.empty() || output.empty())
        return usage();
    std::filesystem::path script(output);
    if (rezPath.empty())
        rezPath = std::filesystem::path(script).replace_extension(".r").string();

    try {
        Kit kit = loadKit(kitPath);
        ScriptSource source = writeScriptSource(kit, kitPath);
        for (const std::string& w : source.warnings)
            std::cerr << "warning: " << w << "\n";
        std::ofstream rez(rezPath, std::ios::binary);
        if (!(rez << source.rez) || (rez.close(), !rez))
            throw Error(rezPath + ": cannot write");

        // The script keeps the output's name in the Finder, without ".bin".
        std::string name = script.filename().string();
        if (script.extension() == ".bin")
            name = script.stem().string();
        name = utf8ToMacRoman(name);
        checkHfsName(name);

        // Written beside the output, then renamed: a failed build never
        // leaves a script that looks complete. Rez picks MacBinary from the
        // ".bin" extension.
        const std::string partial = output + ".partial.bin";
        if (run({REZ_PATH, rezPath, "-I", RINCLUDES_PATH, "-o", partial, "-t", "kajr", "-c", "kajr"}) != 0) {
            std::cerr << rezPath << ": Rez failed\n";
            return 1;
        }
        MacFile compiled = readMacBinary(readFileBytes(partial));
        compiled.name = name;
        writeFileBytes(partial, writeMacBinary(compiled));
        std::filesystem::rename(partial, output);

        std::size_t files = 0, removals = 0;
        for (const KitPackage& p : kit.packages) {
            files += p.files.size();
            removals += p.removals.size();
        }
        std::cout << macRomanToUtf8(kit.name) << ": " << kit.packages.size() << " packages, " << files << " files, "
                  << removals << " removals\n";
        return 0;
    } catch (const std::exception& e) { // Error, or a file system error
        std::cerr << e.what() << "\n";
        return 3; // invalid input
    }
}
