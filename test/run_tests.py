"""Native labyrinth checks. Requires Python 3 and g++; no board is needed."""

from pathlib import Path
import shutil
import subprocess
import sys


def main():
    root = Path(__file__).resolve().parents[1]
    out = root / ".pio" / "native-tests"
    out.mkdir(parents=True, exist_ok=True)
    compiler = shutil.which("g++")
    if not compiler:
        raise SystemExit("g++ is required")

    library = root.parent / "puzzle_bus"
    flags = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
             "-I", str(root / "include"), "-I", str(root / "test" / "host"),
             "-I", str(root / "test" / "host" / "stubs")]

    flags += ["-I", str(library / "include")]
    flags += ["-I", str(root / "test/host/stubs")]

    def build_and_run(name, sources, extra=()):
        exe = out / (name + (".exe" if sys.platform == "win32" else ""))
        subprocess.run([compiler, *flags, *extra,
                        *[str(root / source) for source in sources], str(library / "src/avr/AvrTwi.cpp"),
                        *[str(library / "src/core" / name) for name in ("Protocol.cpp", "Node.cpp", "Master.cpp")], "-o", str(exe)],
                       check=True, timeout=120)
        subprocess.run([str(exe)], check=True, timeout=120)

    game_sources = [
        "test/host/MockBoard.cpp", "src/Application.cpp",
        "src/communication/Node.cpp", "src/game/Maze.cpp", "src/game/Game.cpp",
        "src/game/Keys.cpp", "src/game/Display.cpp", "src/mazes/Levels.cpp",
    ]
    build_and_run("core", ["test/host/core_tests.cpp", *game_sources])
    build_and_run("standalone", ["test/host/standalone_tests.cpp", *game_sources],
                  ["-DLABYRINTH_STANDALONE"])
    build_and_run("hardware", [
        "test/host/hardware_tests.cpp", "src/drivers/Board.cpp",
        "src/drivers/Clock.cpp", "src/drivers/TwiPins.cpp", "src/drivers/Max7219.cpp",
    ], ["-DF_CPU=16000000UL"])


if __name__ == "__main__":
    try:
        main()
    except (subprocess.CalledProcessError, subprocess.TimeoutExpired, OSError) as error:
        print(error, file=sys.stderr)
        raise SystemExit(1)
