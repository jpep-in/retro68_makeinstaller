# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks add_installer() on a copy of examples/hello, in a path with spaces,
with Make and with Ninja when it is installed: a clean build, a second build
that does nothing, and the outputs that a change of the application, of the
kit or of a tool writes again. Also the configurations that are refused, two
kits built in parallel, the disks that DISKS chooses, a project without the
tools, and the module included from the build folder of the tools. A fake
Installer stands for Apple's.

Usage: python3 -I tests/check-cmake.py CMAKE TOOLCHAIN_FILE TOOLS REZ WORK_FOLDER
TOOLS is the folder of InstallerScript and MakeInstaller.
"""
import os
import shutil
import struct
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cmake, toolchain, tools, rez, work = sys.argv[1:6]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
failures = 0


def check(ok, what):
    global failures
    if not ok:
        print("FAIL", what)
        failures += 1


def run(*args):
    return subprocess.run(list(args), capture_output=True, text=True)


def macbinary(name, file_type, creator):
    """A small MacBinary file written by Rez. Its data fork holds a line feed,
    as Apple's Installer does: CMake, reading the header as text, added it."""
    open(f"{work}/{name}.r", "w").close()
    open(f"{work}/{name}.data", "w").write(name + "\n")
    subprocess.run([rez, f"{work}/{name}.r", "--data", f"{work}/{name}.data", "-o", f"{work}/{name}.bin",
                    "-t", file_type, "-c", creator], check=True)
    return f"{work}/{name}.bin"


installer = macbinary("Installer", "APPL", "kajr")
not_installer = macbinary("Notes", "TEXT", "ttxt")
template = bytearray(3 * 512)  # a Driver Descriptor Map, one Apple_HFS partition at block 2
template[0:2] = b"ER"
struct.pack_into(">2sxxLLL", template, 512, b"PM", 1, 2, 1)
template[512 + 48:512 + 57] = b"Apple_HFS"
open(f"{work}/template.hda", "wb").write(template)

# Copies of the tools, to change them; of the module and of the example, in
# the same layout, under a folder with a space.
os.makedirs(f"{work}/tools")
for tool in ("InstallerScript", "MakeInstaller"):
    shutil.copy2(f"{tools}/{tool}", f"{work}/tools/{tool}")
tree = f"{work}/source tree"
shutil.copytree(f"{ROOT}/cmake", f"{tree}/cmake")
shutil.copytree(f"{ROOT}/examples/hello", f"{tree}/examples/hello")
example = f"{tree}/examples/hello"


def configure(build, *options, source=example, generator=None):
    args = [cmake, "-S", source, "-B", build, f"-DMAKEINSTALLER_TOOLS={work}/tools"]
    if source == example:
        args.append(f"-DCMAKE_TOOLCHAIN_FILE={toolchain}")
    if generator:
        args += ["-G", generator]
    return run(*args, *options)


def build(folder):
    result = run(cmake, "--build", folder, "-j", "4")
    check(result.returncode == 0, f"{folder} builds: {result.stdout[-2000:]}{result.stderr}")


def mtimes(folder, names):
    return {n: os.stat(f"{folder}/{n}").st_mtime_ns if os.path.exists(f"{folder}/{n}") else None for n in names}


def changed(before, after):
    return sorted(n for n in before if before[n] != after[n])


def later():
    time.sleep(1.1)  # past the timestamp resolution of the build tools


# Refused configurations, once.
for what, options, message in [
    ("strict mode without an Installer", ["-DMAKEINSTALLER_STRICT=ON"], "MAKEINSTALLER_STRICT is on"),
    ("an Installer that is not one", [f"-DAPPLE_INSTALLER={not_installer}"], "is not Apple's Installer 4.x"),
    ("an absent Installer", [f"-DAPPLE_INSTALLER={work}/Absent.bin"], "is not found"),
    ("a driver image that is not one", [f"-DAPPLE_INSTALLER={installer}", f"-DMAKEINSTALLER_DRIVER_FROM={installer}"],
     "is not a partitioned disk image"),
]:
    result = configure(f"{work}/refused", *options)
    check(result.returncode != 0 and message in result.stderr, f"{what} refused: {result.stderr.strip()[-300:]}")
    shutil.rmtree(f"{work}/refused")

os.makedirs(f"{work}/kits")
for name in ("One", "Two"):
    shutil.copy2(installer, f"{work}/kits/{name}.bin")  # any MacBinary file will do as a source
    open(f"{work}/kits/{name}.yaml", "w").write(
        f"name: {name}\npackages:\n  - name: {name}\n    files: [{{ name: {name}, source: {name}.bin, folder: target-disk }}]\n")
open(f"{work}/kits/CMakeLists.txt", "w").write(f"""\
cmake_minimum_required(VERSION 3.20)
project(Kits NONE)
list(APPEND CMAKE_MODULE_PATH "{tree}/cmake")
include(add_installer)
add_installer(One KIT One.yaml)
add_installer(Two KIT Two.yaml)
""")
result = configure(f"{work}/kits/build", f"-DAPPLE_INSTALLER={installer}", source=f"{work}/kits")
check(result.returncode == 0, f"two kits configured: {result.stderr}")
build(f"{work}/kits/build")
check(all(os.path.exists(f"{work}/kits/build/{n}") for n in ("One Script.bin", "One.dsk", "Two Script.bin", "Two.dsk")),
      "two kits built in parallel")
kits = open(f"{work}/kits/CMakeLists.txt").read()
open(f"{work}/kits/CMakeLists.txt", "a").write("add_installer(Three KIT One.yaml DISKS hda)\n")
result = configure(f"{work}/kits/hda", f"-DAPPLE_INSTALLER={installer}", source=f"{work}/kits")
check(result.returncode != 0 and "DISKS hda needs MAKEINSTALLER_DRIVER_FROM" in result.stderr,
      f"DISKS hda without a driver image refused: {result.stderr.strip()[-300:]}")
shutil.rmtree(f"{work}/kits/hda")
result = configure(f"{work}/kits/hda", f"-DAPPLE_INSTALLER={installer}",
                   f"-DMAKEINSTALLER_DRIVER_FROM={work}/template.hda", source=f"{work}/kits")
build(f"{work}/kits/hda")
check(os.path.exists(f"{work}/kits/hda/Three.hda") and not os.path.exists(f"{work}/kits/hda/Three.dsk")
      and os.path.exists(f"{work}/kits/hda/One.hda") and os.path.exists(f"{work}/kits/hda/One.dsk"),
      "DISKS hda writes the .hda alone; without DISKS, both disks")
check("One.yaml" in open(f"{work}/kits/hda/Three.hda.d").read(), "the depfile of a disk names the kit")

# Without the tools: no installer target, unless the strict mode is on.
os.makedirs(f"{work}/no tools")
open(f"{work}/kits/CMakeLists.txt", "w").write(kits)
result = run(cmake, "-S", f"{work}/kits", "-B", f"{work}/kits/without", f"-DMAKEINSTALLER_TOOLS={work}/no tools")
check(result.returncode == 0 and "not found, no installer" in result.stdout, f"configured without the tools: {result.stderr}")
build(f"{work}/kits/without")
check(not os.path.exists(f"{work}/kits/without/One Script.bin"), "without the tools, nothing is written")
result = run(cmake, "-S", f"{work}/kits", "-B", f"{work}/kits/strict", f"-DMAKEINSTALLER_TOOLS={work}/no tools",
             "-DMAKEINSTALLER_STRICT=ON")
check(result.returncode != 0 and "MakeInstaller not found" in result.stderr, "without the tools, the strict mode fails")

# The module from the build folder of the tools, found through MAKEINSTALLER_TOOLS.
check(os.path.exists(f"{tools}/add_installer.cmake"), "the build folder of the tools holds the module")
open(f"{work}/kits/CMakeLists.txt", "w").write(kits.replace(f'list(APPEND CMAKE_MODULE_PATH "{tree}/cmake")\ninclude(add_installer)',
                                                             'list(APPEND CMAKE_MODULE_PATH "${MAKEINSTALLER_TOOLS}")\n'
                                                             'include(add_installer OPTIONAL)'))
result = run(cmake, "-S", f"{work}/kits", "-B", f"{work}/kits/beside", f"-DMAKEINSTALLER_TOOLS={tools}",
             f"-DAPPLE_INSTALLER={installer}")
check(result.returncode == 0, f"module included from the tools' folder: {result.stderr}")
build(f"{work}/kits/beside")
check(os.path.exists(f"{work}/kits/beside/One.dsk"), "the module beside the tools writes the disk")
open(f"{work}/kits/CMakeLists.txt", "w").write(kits)
with open(f"{work}/kits/CMakeLists.txt", "a") as f:
    f.write("add_installer(Three KIT One.yaml SIZES 800K)\n")
result = configure(f"{work}/kits/build", source=f"{work}/kits")
check(result.returncode != 0 and "unexpected or empty argument" in result.stderr, "an unknown argument refused")

generators = ["Unix Makefiles"] + (["Ninja"] if shutil.which("ninja") else [])
for generator in generators:
    tag = generator.split()[-1].lower()
    plain = f"{work}/{tag} without Installer"
    result = configure(plain, generator=generator)
    check(result.returncode == 0 and "the script is written, not the disks" in result.stdout,
          f"{generator}: configured without an Installer: {result.stderr}")
    build(plain)
    check(os.path.exists(f"{plain}/Hello Kit Script.bin") and not os.path.exists(f"{plain}/HelloKit.dsk"),
          f"{generator}: without an Installer, the script and no disk")

    out = f"{work}/{tag} build"
    result = configure(out, f"-DAPPLE_INSTALLER={installer}", f"-DMAKEINSTALLER_DRIVER_FROM={work}/template.hda",
                       generator=generator)
    check(result.returncode == 0, f"{generator}: configured: {result.stderr}")
    build(out)
    names = ["Hello.bin", "Hello Kit Script.bin", "HelloKit.dsk", "HelloKit.hda"]
    first = mtimes(out, names)
    check(None not in first.values(), f"{generator}: clean build writes {names}: {first}")
    if None in first.values():
        continue
    check(os.path.getsize(f"{out}/HelloKit.dsk") == 819200 and os.path.getsize(f"{out}/HelloKit.hda") == 1024 + 819200,
          f"{generator}: disk sizes")
    depfile = open(f"{out}/HelloKit.d").read()
    check("InstallerScriptTypes.r" in depfile and "Hello.bin" in depfile and "kit.yaml" in depfile,
          f"{generator}: the depfile names the kit, the Rez types and the source")

    later()
    build(out)
    second = mtimes(out, names)
    check(changed(first, second) == [], f"{generator}: second build does nothing: {changed(first, second)}")

    for what, change, expected in [
        ("the application", lambda: open(f"{example}/hello.c", "a").write("// changed\n"), names),
        ("the kit", lambda: open(f"{example}/kit.yaml", "a").write("# changed\n"), names[1:]),
        ("MakeInstaller", lambda: os.utime(f"{work}/tools/MakeInstaller"), names[2:]),
        ("InstallerScript", lambda: os.utime(f"{work}/tools/InstallerScript"), names[1:]),
    ]:
        before = mtimes(out, names)
        later()
        change()
        build(out)
        written = changed(before, mtimes(out, names))
        check(written == sorted(expected), f"{generator}: a change of {what} writes {sorted(expected)}, not {written}")

print("failed" if failures else "all checks passed")
sys.exit(1 if failures else 0)
