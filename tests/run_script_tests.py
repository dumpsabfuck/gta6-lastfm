"""Runs the script tests (*.test.luau) in VISE's fake game.

    python tests/run_script_tests.py <VISE SDK folder> [scripts folder of the Linux mod]

VISE's runner only knows mods that are loose in the scripts folder, so the package is copied to look like one. The Linux
mod already is one.
"""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

TESTS = Path(__file__).resolve().parent
SCRIPTS = TESTS.parent / "package" / "scripts"


def copy_loose(source: Path, target: Path) -> None:
    for script in source.rglob("*.luau"):
        copy = target / script.relative_to(source)
        copy.parent.mkdir(parents=True, exist_ok=True)
        text = script.read_text(encoding="utf-8").replace('require("@/', 'require("')
        copy.write_text(text, encoding="utf-8", newline="\n")


def main() -> int:
    sdk = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as folder:
        mod, tests = Path(folder, "mod"), Path(folder, "tests")
        if len(sys.argv) > 2:
            shutil.copytree(sys.argv[2], mod)
        else:
            copy_loose(SCRIPTS, mod)
        tests.mkdir()
        for test in TESTS.glob("*.test.luau"):
            text = test.read_text(encoding="utf-8")
            for module in (mod / "lib" / "lastfm").glob("*.luau"):  # where the Linux mod has them
                text = text.replace(f'require("{module.stem}")', f'require("lastfm/{module.stem}")')
            (tests / test.name).write_text(text, encoding="utf-8", newline="\n")

        command = [
            sdk / "bin" / "vise-mod-test.exe", mod,
            "--tests", tests,
            "--lib", sdk / "scripts" / "lib",
            "--natives", sdk / "profiles" / "natives.1.0.2.1.json",
            "--plugin", sdk / "bin" / "vise-luau.asi",
        ]
        return subprocess.run(command).returncode


if __name__ == "__main__":
    sys.exit(main())
