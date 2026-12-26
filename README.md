# sysvoid-os

A fast Linux desktop for people who want a familiar workspace, local control and the option to run Windows applications in a virtual machine.

## Vision

Build the system again from a blank repository. Write our own desktop controls, setup logic and integration services in modern C++ with Qt and KDE Plasma. Preserve the familiar experience through behavior and visual references. Keep existing project code out of the implementation. Track external software separately, including applications sourced directly from WildOS upstream, with versions, licenses and attribution.

## What the desktop should do

- Open a searchable Start menu, pin apps, align the taskbar left or center, and coordinate backgrounds and accent colors with local time.
- Put File Explorer, Mail and the rest of the upstream application suite within reach. Offer one Settings experience for accounts, personalization, devices, recovery and updates.
- Offer optional Windows Mode with hardware checks, isolated virtualization and clear licensing instructions.
- Guide people from the boot selector through Calamares installation, Secure Boot and Machine Owner Key (MOK) enrollment, first login and recovery. Preserve existing operating systems and explain disk changes before applying them.

## Engineering commitments

Track current supported Linux, Plasma, Qt, Calamares and Python releases. Record the versions actually shipped in each image. Measure boot time, idle memory, app launch latency and frame pacing on repeatable test systems.

Beta gets new builds first. Stable receives tested builds after installation, upgrade, rollback, hardware and security checks pass. Publish checksums, release notes and instructions with each release.

This is the project vision. No stable release is available yet.
