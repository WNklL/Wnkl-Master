from pathlib import Path
import glob
import shutil
import subprocess
import sys

workspace = Path(__file__).resolve().parent
build_dir = workspace / "build"
built_client = build_dir / "Falconia.exe"
built_server = build_dir / "Falconia-Server.exe"

if len(sys.argv) > 1:
    targets = [Path(arg).resolve() for arg in sys.argv[1:]]
elif (workspace.parent / "Ao" / "WNKL").exists():
    targets = [workspace.parent / "Ao" / "WNKL"]
else:
    targets = [workspace / "dist" / "Falconia"]

print("Stopping any running Falconia / WNKL / DDNet client or server processes...")
try:
    subprocess.run(
        [
            "powershell",
            "-Command",
            "Stop-Process -Name 'Falconia', 'Falconia-Server', 'WNKL', 'WNKL-Server', 'DDNet', 'DDNet-Server' -Force -ErrorAction SilentlyContinue",
        ],
        capture_output=True,
    )
except Exception:
    pass

if not built_client.exists():
    raise FileNotFoundError(f"Built client not found: {built_client}")

src_data = workspace / "data" if (workspace / "data").exists() else build_dir / "data"

for dst_dir in targets:
    print(f"Deploying lightweight Falconia v3.12.0 build to {dst_dir}...")
    dst_dir.mkdir(parents=True, exist_ok=True)

    shutil.copy2(built_client, dst_dir / "Falconia.exe")
    if built_server.exists():
        shutil.copy2(built_server, dst_dir / "Falconia-Server.exe")

    # Remove legacy WNKL executables so the user always launches Falconia.exe
    for legacy_exe in ("WNKL.exe", "WNKL-Server.exe"):
        legacy_path = dst_dir / legacy_exe
        if legacy_path.exists():
            try:
                legacy_path.unlink()
            except OSError:
                pass

    # Copy runtime DLLs from build directory
    for dll_path in glob.glob(str(build_dir / "*.dll")):
        shutil.copy2(dll_path, dst_dir / Path(dll_path).name)

    # Copy steam_appid.txt; preserve existing custom storage.cfg if already configured in target
    for cfg_name in ("steam_appid.txt", "storage.cfg"):
        dst_cfg = dst_dir / cfg_name
        if cfg_name == "storage.cfg" and dst_cfg.exists():
            continue
        src_cfg = build_dir / cfg_name if (build_dir / cfg_name).exists() else workspace / cfg_name
        if src_cfg.exists():
            shutil.copy2(src_cfg, dst_cfg)

    # Sync essential data directory while keeping target lightweight (avoid copying extra dev test maps)
    dst_data = dst_dir / "data"
    if src_data.exists():
        existing_maps = set()
        if (dst_data / "maps").exists():
            existing_maps = {p.name for p in (dst_data / "maps").iterdir() if p.is_file()}

        def _ignore_extra_maps(cur_dir: str, names: list[str]) -> set[str]:
            if existing_maps and Path(cur_dir).resolve() == (src_data / "maps").resolve():
                return {n for n in names if n not in existing_maps}
            return set()

        shutil.copytree(src_data, dst_data, ignore=_ignore_extra_maps, dirs_exist_ok=True)

print("Deployment complete! Falconia.exe, Falconia-Server.exe, DLLs, and lightweight data/ are up to date.")
