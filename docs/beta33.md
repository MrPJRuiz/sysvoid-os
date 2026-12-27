# sysVoid OS 0.5.0 Beta 33

[PC testing guide](../INSTALL.md) · [ISO checksum](sysvoid-os-0.5.0-beta.33-amd64.iso.sha256)

## Desktop

New profiles start with **My Computer** in the top-left corner. It opens the system volume in File Explorer. The personal folder, Recycle Bin and guide follow it. The live USB also has the installer at the bottom. Drag icons to rearrange them. Existing saved layouts are left alone.

![Live desktop with My Computer first](desktop33.jpg)

## Resource management

- **Application caching.** After 35 seconds, the session checks available RAM and Linux CPU, memory and I/O pressure. On a quiet system with at least 7 GiB of usable memory and 3 GiB available, it can request up to 12 MiB of executable and library pages from the kernel. The ceiling rises to 24 MiB on larger systems. The helper checks for battery discharge and GameBoost before reading. Pages remain reclaimable. No apps are opened.
- **Login.** Software Store notifications start through a 45-second user timer, with immediate fallback if scheduling fails. Manual checks work as before. The normal indexer startup moves to a deferred target after 75 seconds, with retries while gaming. A D-Bus search request can activate it earlier.
- **Low memory.** LZ4 compressed swap can grow to 75% of reported RAM on small machines. The maximum is 4 GiB on midrange machines and half of RAM up to 8 GiB on larger ones. This is logical capacity, allocated as needed.
- **Indexing.** Baloo runs with idle I/O priority, a low CPU priority and a separate background slice. Its limit starts at 15% of one CPU. KDE’s idle signal can raise it to 80% when pressure is low and GameBoost is inactive. Input or a game returns it to the lower limit. GameBoost’s existing pause and resume behavior is preserved.
- **GameBoost.** Profiles using GameMode also request a separate systemd scope for each game and its children. CPU weight is 300 and I/O weight is 200, compared with a normal weight of 100. These are relative shares under contention, subject to available controllers. They do not reserve CPU cores. If the request fails, the game launch continues.

## Testing

Staged from the verified Beta 32 filesystem with rebuilt sysVoid components. Five native tests and thirteen staged suites passed. These include cache policy, the desktop layout, GameBoost, Steam preferences, graphics, offline packages and a compatibility scan of 6,209 ELF files. Packaged-media checks verified the offline bundles.

Two offline Secure Boot live VMs verified the first shortcut at 1280 × 800 and 1920 × 1080. Opening it launched File Explorer on the system volume. The 4 GiB VM reported 2,940,668 KiB of ZRAM swap. A test command launched through GameBoost received CPU weight 300 and I/O weight 200. The indexer slice reported 150 ms of CPU time per second during use, 800 ms after idle and 150 ms again after input. A desktop D-Bus request activated Baloo early, so the delayed target does not guarantee a completely idle startup.

The 8 GiB VM logged a 12 MiB cache request and the delayed notification service launch. The cache advice does not guarantee those pages remain in memory. These are behavior checks, without a measured cold-start or gaming frame-rate gain. No physical hardware test or fresh installation was performed for this release.
