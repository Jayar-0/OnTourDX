"""Start a translator with local dependencies in an isolated interpreter."""
from pathlib import Path
import runpy
import sys

if __name__ == "__main__":
    sys.argv.pop(0)
    script = Path(sys.argv[0]).resolve()
    sys.path[:0] = [str(script.parent), str(Path.cwd().parent / "packages")]
    runpy.run_path(str(script), run_name="__main__")
