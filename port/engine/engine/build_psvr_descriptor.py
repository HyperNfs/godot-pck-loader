#!/usr/bin/env python3
"""Compile the private RADV bridge using the actual ICD compilation command."""
import argparse
from pathlib import Path
import shlex
import subprocess

PIN = "1a59cc147b54e3970814b37313e2f27357672e9d"
OBJECT = "src/amd/vulkan/libvulkan_radeon.a.p/radv_image_view.c.o"


def replace_outputs(command, source, output):
    args = shlex.split(command)
    for flag, value in (("-c", str(source)), ("-o", str(output)),
                        ("-MF", str(output) + ".d"), ("-MQ", str(output))):
        if args.count(flag) != 1 or args.index(flag) + 1 >= len(args):
            raise ValueError(f"Unexpected Mesa compile command: {flag}")
        args[args.index(flag) + 1] = value
    return args


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mesa-build", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        command = "clang '-DVALUE=two words' -MF old.d -MQ old.o -o old.o -c old.c"
        assert replace_outputs(command, "new.c", "new.o") == [
            "clang", "-DVALUE=two words", "-MF", "new.o.d", "-MQ", "new.o", "-o", "new.o", "-c", "new.c"]
        try:
            replace_outputs("clang -c old.c", "new.c", "new.o")
        except ValueError:
            pass
        else:
            raise AssertionError("Missing output/dependency flags accepted")
        print("PASS: PSVR compile-command substitution and rejection")
        return
    if not args.mesa_build or not args.output:
        parser.error("--mesa-build and --output are required")
    build = args.mesa_build.resolve(strict=True)
    pin = subprocess.check_output(["git", "-C", str(build.parent), "rev-parse", "HEAD"], text=True).strip()
    if pin != PIN:
        parser.error(f"Bridge requires the reviewed Mesa commit {PIN}; got {pin}")
    source = Path(__file__).resolve().parent / "mesa/psvr_image_descriptor.c"
    output = args.output.resolve()
    if output == build / OBJECT or output.suffix != ".o":
        parser.error("Output must be a separate .o, not the original Mesa object")
    output.parent.mkdir(parents=True, exist_ok=True)
    commands = subprocess.check_output(["ninja", "-C", str(build), "-t", "commands", OBJECT], text=True)
    command = replace_outputs(commands.splitlines()[-1], source, output)
    subprocess.run(command, cwd=build, check=True)
    output.with_suffix(".command.txt").write_text(shlex.join(command) + "\n")
    print(f"PASS: native PSVR descriptor bridge compiled against pinned RADV: {output}")


if __name__ == "__main__":
    main()
