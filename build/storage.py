"""Transfer only the checked new partitions to Calamares' mount jobs."""
import json
import subprocess
import html
import libcalamares


def pretty_name():
    return "Check filesystems and prepare sysVoid OS space. Do not power off."


def run():
    job = subprocess.run(["/usr/bin/systemd-inhibit", "--what=sleep:shutdown", "--why=Preparing disk space", "/usr/sbin/sysvoid-provision", "--allocate"],
                         capture_output=True, text=True, check=False, env={"PATH": "/usr/sbin:/usr/bin", "LC_ALL": "C.UTF-8"})
    if job.returncode:
        return ("Storage checks stopped installation", html.escape(job.stderr[-600:]))
    with open("/run/udev/sysvoid-install/mounts", encoding="utf-8") as f:
        mounts = json.load(f)
    store = libcalamares.globalstorage
    store.insert("firmwareType", "efi")
    store.insert("efiSystemPartition", "/boot/efi")
    store.insert("partitions", mounts)
    store.insert("partitionChoices", {"swap": "none"})
    return None
