// SPDX-License-Identifier: GPL-3.0-or-later
// InstallerScript KIT.yaml -o SCRIPT.bin [--rez SCRIPT.r] [--sources FOLDER]... [--depfile FILE]
// InstallerScript --check SCRIPT.bin
// Writes the Installer script of a kit: its Rez source (beside the script,
// unless --rez says where), then the script compiled by Rez with
// InstallerScriptTypes.r, in MacBinary, published only once its checks
// pass. The kit's relative sources are looked for in each --sources FOLDER
// in turn, or else beside the kit. --depfile writes the files the script
// was made from, as a Make rule for build systems. --check checks a script
// that exists. Exit codes: 0 success, 1 Rez failed, 2 the script fails its
// checks, 3 invalid input.
#include "check.h"
#include "error.h"
#include "kit.h"
#include "macbinary.h"
#include "macroman.h"
#include "script.h"
#include "sources.h"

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

// Prints the checks of a script; returns true if it passes them.
bool passes(const std::string& path, const CheckResult& result)
{
    for (const std::string& w : result.warnings)
        std::cerr << path << ": warning: " << w << "\n";
    for (const std::string& e : result.errors)
        std::cerr << path << ": " << e << "\n";
    return result.errors.empty();
}

// A Make rule, the format of depfiles: TARGET depends on INPUTS.
// shortcut: only spaces and '#' are escaped; escape '$' and '\' as well
// when a path needs them.
void writeDepfile(const std::string& path, const std::string& target, const std::vector<std::string>& inputs)
{
    auto escaped = [](const std::string& name) {
        std::string e;
        for (char c : name) {
            if (c == ' ' || c == '#')
                e += '\\';
            e += c;
        }
        return e;
    };
    std::ofstream depfile(path, std::ios::binary);
    depfile << escaped(target) << ":";
    for (const std::string& input : inputs)
        depfile << " \\\n  " << escaped(input);
    depfile << "\n";
    if (depfile.close(), !depfile)
        throw Error(path + ": cannot write");
}

int usage()
{
    std::cerr << "usage: InstallerScript KIT.yaml -o SCRIPT.bin [--rez SCRIPT.r] [--sources FOLDER]... [--depfile FILE]\n"
                 "       InstallerScript --check SCRIPT.bin\n";
    return 3;
}

} // namespace

int main(int argc, char** argv)
{
    std::string kitPath, output, rezPath, checkPath, depfile;
    std::vector<std::string> folders;
    for (int k = 1; k < argc; ++k) {
        const std::string arg = argv[k];
        if ((arg == "-o" || arg == "--rez" || arg == "--check" || arg == "--depfile") && k + 1 < argc)
            (arg == "-o" ? output : arg == "--rez" ? rezPath : arg == "--check" ? checkPath : depfile) = argv[++k];
        else if (arg == "--sources" && k + 1 < argc)
            folders.push_back(argv[++k]);
        else if (kitPath.empty() && !arg.empty() && arg[0] != '-')
            kitPath = arg;
        else
            return usage();
    }

    try {
        if (!checkPath.empty()) {
            if (!kitPath.empty() || !output.empty() || !folders.empty() || !depfile.empty())
                return usage();
            const MacFile script = readMacBinary(readFileBytes(checkPath));
            return passes(checkPath, checkScript(readResources(script.rsrc))) ? 0 : 2;
        }
        if (kitPath.empty() || output.empty())
            return usage();
        std::filesystem::path script(output);
        if (rezPath.empty())
            rezPath = std::filesystem::path(script).replace_extension(".r").string();

        Kit kit = loadKit(kitPath);
        ScriptSource source = writeScriptSource(kit, kitPath, sourceFolders(kitPath, folders));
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
        if (!passes(output, checkScript(readResources(compiled.rsrc), source.resources))) {
            std::filesystem::remove(partial);
            return 2;
        }
        compiled.name = name;
        writeFileBytes(partial, writeMacBinary(compiled));
        std::filesystem::rename(partial, output);
        if (!depfile.empty()) {
            std::vector<std::string> inputs = {kitPath, RINCLUDES_PATH "/InstallerScriptTypes.r"};
            inputs.insert(inputs.end(), source.sourcePaths.begin(), source.sourcePaths.end());
            writeDepfile(depfile, output, inputs);
        }

        std::size_t files = 0, removals = 0, resources = 0;
        for (const KitPackage& p : kit.packages) {
            files += p.files.size();
            removals += p.removals.size();
            resources += p.resources.size();
        }
        std::cout << macRomanToUtf8(kit.name) << ": " << kit.packages.size() << " packages, " << files << " files, "
                  << removals << " removals, " << resources << " resources\n";
        return 0;
    } catch (const std::exception& e) { // Error, or a file system error
        std::cerr << e.what() << "\n";
        return 3; // invalid input
    }
}
