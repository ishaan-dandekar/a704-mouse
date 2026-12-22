#!/usr/bin/env python3
"""Export decompilation for selected GamingMouse.exe call sites via PyGhidra."""

import argparse
import sys
from pathlib import Path


TARGETS = (
    0x004158A6, 0x004158B6, 0x004158E1, 0x00415904, 0x00415940,
    0x00415972, 0x00415AB4, 0x00415AC1, 0x00417D68, 0x00417EA0,
    0x00418A85, 0x00418BF0, 0x00418C75, 0x00418D11, 0x00418FB8,
    0x00419F95, 0x00419FB1, 0x00419FCD, 0x0041C875, 0x0041DD47,
    0x0042779D, 0x004277D3, 0x004279AB, 0x004279E6, 0x00428738,
    0x004287F9, 0x00431FB8, 0x0043204B,
)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ghidra", type=Path, required=True)
    parser.add_argument("--python-packages", type=Path, required=True)
    parser.add_argument("--project", type=Path, required=True)
    parser.add_argument("--project-name", default="MouseResearch")
    parser.add_argument("--program-path", default="/GamingMouse.exe")
    parser.add_argument("--timeout", type=int, default=60)
    args = parser.parse_args()

    sys.path.insert(0, str(args.python_packages))
    import pyghidra

    pyghidra.start(install_dir=args.ghidra)
    from ghidra.app.decompiler import DecompInterface

    project = pyghidra.open_project(args.project, args.project_name)
    try:
        with pyghidra.program_context(project, args.program_path) as program:
            monitor = pyghidra.task_monitor()
            decompiler = DecompInterface()
            if not decompiler.openProgram(program):
                raise RuntimeError("Decompiler could not open the imported program")

            functions = {}
            manager = program.getFunctionManager()
            address_space = program.getAddressFactory().getDefaultAddressSpace()
            for target in TARGETS:
                address = address_space.getAddress(target)
                function = manager.getFunctionContaining(address)
                label = "<none>" if function is None else (
                    f"{function.getName()} @ {function.getEntryPoint()}"
                )
                print(f"TARGET 0x{target:08x} function={label}")
                if function is not None:
                    functions[int(function.getEntryPoint().getOffset())] = function

            for function in functions.values():
                monitor.checkCancelled()
                entry = function.getEntryPoint()
                size = function.getBody().getNumAddresses()
                print(f"\n===== {function.getName()} @ {entry} size={size} =====")
                result = decompiler.decompileFunction(function, args.timeout, monitor)
                if result.decompileCompleted() and result.getDecompiledFunction() is not None:
                    print(result.getDecompiledFunction().getC())
                else:
                    print(f"DECOMPILE_FAILED {result.getErrorMessage()}")
            decompiler.dispose()
    finally:
        project.close()


if __name__ == "__main__":
    main()
