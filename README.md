# PowerVM

A native front end for QEMU on Renku OS and Haiku, with NVMM hardware
acceleration (Intel VT-x / AMD SVM through the NVMM driver). Make machines, start
them, shut them down: QEMU shows each one in its own window.

![PowerVM's main window](screenshots/main-window.png)
![The New machine window](screenshots/new-machine.png)

A Renku OS guest at its Welcome screen in QEMU's window, started from PowerVM (on
Renku OS, itself in a VM; this run was emulated, see Status):

![A running machine](screenshots/running.png)

## Needs

- Renku OS (or a Haiku nightly) with the NVMM driver: `/dev/misc/nvmm`. Without it,
  machines still run, emulated (much slower).
- QEMU from HaikuPorts: `pkgman install qemu` (8.2.2 rev 6 or newer is built with NVMM).
- Only x86_64 guests are accelerated, on an x86_64 host.

## Use

- **New…** asks for a name, memory, processors, the hard disk size and an optional
  ISO image. Each machine is a folder in `~/PowerVM/<name>/`: `machine` (settings),
  `disk.qcow2` and `qemu.log`.
- **Start** (or double-click) boots it: the hard disk first, then the optical disc,
  so an empty disk boots the installer and an installed one boots straight up.
- **Shut down** presses the machine's ACPI power button. **Machine > Power off** stops
  it at once.
- **Machine > Move to Trash** moves the machine's folder to the Trash; Tracker can
  restore it.
- If QEMU stops with an error, PowerVM shows the end of `qemu.log`.

## Build

On Renku or Haiku with `gcc` and the system headers (`haiku_devel`):

    make            # ./PowerVM
    make test       # host-side test of the QEMU command line (any OS)

## Status

| Platform | State |
|---|---|
| Renku OS nightly build00103, x86_64 | Builds; New, Settings, Start, Shut down, Power off tested in a QEMU/KVM VM with nested VT-x. NVMM starts ("accelerator is operational"), but the guest then stalls at a blank desktop; emulated, it boots. Not yet tried on real hardware. |
| Haiku R1/beta6 | Not supported: beta6 has no NVMM. |

Not done yet: snapshots, network and USB settings, shared folders, an embedded
guest display, sound.

## Licence

MIT
