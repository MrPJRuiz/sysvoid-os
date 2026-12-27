# sysVoid OS 0.5.0 Beta 32

[PC testing guide](../INSTALL.md) · [ISO checksum](sysvoid-os-0.5.0-beta.32-amd64.iso.sha256) · [Launch samples](launch32.csv)

## Launch measurements

| App | Beta 31 median | Beta 32 median |
| --- | ---: | ---: |
| Settings | 61.45 ms | 44.78 ms |
| Gaming in Settings | 95.99 ms | 44.18 ms |
| Start | 34.19 ms | 35.98 ms |
| File Explorer | 79.52 ms | 80.00 ms |

Each measurement covers a fresh process with warm disk caches, from spawning the command to the first mapped X window larger than 360 × 260. The test used Xvfb at 1920 × 1080, a private D-Bus session and 1,000 synthetic Steam game manifests. Each median uses 11 runs after one warm-up. This measures window appearance. Hardware details and game lists finish asynchronously. Cold starts, full interactivity, game loading, Wayland performance and frame rates require separate measurements. Start and File Explorer showed no speedup here.

In three isolated offscreen trials per version, median proportional set size for the desktop coordinator two seconds after launch went from 26,814 KiB to 24,482 KiB. Shared memory accounting varies with other processes. This measures one process only.

## Changes

- Settings shows the window before collecting GPU and Secure Boot details. Gaming reads manifests in the background and avoids scanning duplicate Steam library paths. Opening Gaming no longer starts GameMode just to populate a tooltip.
- File Explorer fetches recent file metadata and mounted volumes in the background. Typing filters existing recent entries. Start reuses the home directory listing while its menu is open.
- A Qt Core process coordinates the session. File change notifications handle appearance settings, gaming preferences and trash status. A once-per-minute check handles time changes and missed appearance notifications.
- The Steam helper stays out of memory until Steam is installed or a profile exists. It watches preference and client changes, checks for idle clients every 30 seconds and rechecks a running client every 2.5 seconds. It still verifies that Steam has exited before writing launch options.
- New profiles use half-duration KDE animations. Existing user preferences are preserved during deployment. Local print requests, queued jobs and connected printers can start CUPS on demand.

## Verification

The ISO uses the verified Beta 31 filesystem with rebuilt desktop components. Five native tests and twelve staged suites passed, including theme, display scaling, graphics, package compatibility, offline bundles and first-login helpers. A test with a simulated Steam process verified deferred work, exit detection and repeated atomic preference replacements. Packaged-media checks verified embedded files and offline bundle checksums.

The offline Secure Boot live VM used two virtual CPU cores and 4 GiB of RAM. Start search, Settings, Gaming, File Explorer and the night theme worked. The Steam helper was absent before Steam installation. The desktop activated CUPS by login despite the removed boot dependency. No CUPS memory saving is assumed. One sample with Konsole open showed 1,218 MiB used and 2,610 MiB available. This is a live VM observation, with no matched whole-system baseline.

Physical hardware, an installed-system cold boot, signed-in Steam games and actual printer output remain untested in this pass.
