# PowerVM

![PowerVM: Virtual machines, native and fast. Screenshots of the machine settings and the main window](docs/hero.png)

A native front end for QEMU on Renku OS and Haiku, with NVMM hardware
acceleration (Intel VT-x / AMD SVM through the NVMM driver). Make machines, start
them, shut them down: QEMU shows each one in its own window.

## Screenshots

![PowerVM's main window](docs/screenshots/haiku-main-window.png)

The main window on Renku OS: the machine list and the selected machine's hardware.

![The machine settings window](docs/screenshots/haiku-settings.png)

A machine's settings, System tab.

## Needs

- Haiku R1/beta6 or Renku OS, x86_64, with the NVMM driver (`/dev/misc/nvmm`; both
  have it). Without it, machines still run, emulated (much slower).
- QEMU from HaikuPorts (8.2.2 rev 6 or newer is built with NVMM). The package installs
  it.
- Only x86_64 guests are accelerated, on an x86_64 host. There's no arm64 package: NVMM
  is x86 only and Renku's arm64 ports have no QEMU.

## Install

    pkgman install ./powervm-0.1.0-1-x86_64.hpkg

## Use

- **New…** and **Settings…** set up the virtual hardware, in five tabs:

  | Tab | Settings |
  |---|---|
  | System | Memory, processors, chipset (Q35 or i440FX), firmware (BIOS or UEFI), boot order, NVMM acceleration, mouse integration (USB tablet) |
  | Display | Graphics adapter: Standard VGA, VirtIO GPU, VMware SVGA II, Cirrus Logic GD5446 |
  | Storage | Disk controller (IDE/SATA, VirtIO, NVMe), hard disk size, optical disc (ISO image) |
  | Audio | Intel HD Audio, Intel AC'97, Sound Blaster 16 or none, played through the system mixer |
  | Network | Intel PRO/1000, Intel 82574L, Realtek RTL8139, VirtIO or not connected; NAT through the host |

  Each machine is a folder in `~/PowerVM/<name>/`: `machine` (settings),
  `disk.qcow2`, `qemu.log`, and `efivars.fd` for UEFI machines.
- **Start** (or double-click) boots it. With the default boot order an empty disk
  falls through to the optical disc, so a new machine boots its installer and an
  installed one boots straight up.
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
| Renku OS nightly build00103, x86_64 | Builds; New, Settings, Start, Shut down, Power off tested in a QEMU/KVM VM with nested VT-x. A UEFI machine with NVMe, VMware SVGA, AC'97 and RTL8139 boots Renku's installer (emulated). NVMM starts ("accelerator is operational"), but the guest then stalls at a blank desktop; emulated, it boots. Not yet tried on real hardware. |
| Haiku R1/beta6, x86_64 | Release package built and tested here; see the release notes. |

Not done yet: snapshots, port forwarding, USB passthrough, shared folders, a second
hard disk, an embedded guest display. Sound plays but can't record: QEMU's Haiku audio
backend is output only.

## Licence

MIT
