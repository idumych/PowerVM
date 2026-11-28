# Test plan: PowerVM

## Fixtures

A Haiku R1/beta6 anyboot ISO in the guest at `/boot/home/test.iso` (the test machine
boots it, so Shut down has a guest that answers the ACPI power button). QEMU comes with
the package (`cmd:qemu_img`).

## Fresh state

Delete `~/PowerVM/Test {p}` and `~/config/settings/PowerVM` before launching.

## Feature checks

### create-machine
Steps: click "New…"; type "Test {p}" in "Name"; on the Storage tab type
`/boot/home/test.iso` in "Optical disc"; on the System tab untick "Use NVMM hardware
acceleration" (a nested test VM stalls under NVMM); click "Create".
PASS when: `ls ~/PowerVM/"Test {p}"` lists `disk.qcow2` and `machine`
(`{p}-machine.txt`), and the list shows "Test {p}".

### start-machine
Steps: select "Test {p}", click "Start", wait 150 s.
PASS when: `ps` shows `qemu-system-x86_64 -name Test {p}` (`{p}-qemu.txt`) and OCR of
PowerVM's window shows "Running" (`{p}-screen.txt`).

### shut-down
Steps: wait until the guest shows its desktop (QEMU monitor screendump), click
"Shut down" in PowerVM.
PASS when: within 90 s the QEMU process is gone (`{p}-shutdown.txt` says `qemu gone`)
and PowerVM's details say "Powered off".
