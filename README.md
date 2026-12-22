<<<<<<< HEAD
# Mega Drive

A core for TRX64U MultiCore on the C64 Ultimate and the Ultimate 64 Elite II (XC7A50T). The core is `cores/megadrive/`; its ID register
reads `MEGA`.

The machine is the Mega Drive as fpgagen implements it: a 68000, a Z80, the VDP, a YM2612 and an SN76489. A `.bin`, `.gen`, `.md` or
`.zip` cartridge (at most 4 MiB, no battery RAM) is loaded from the file browser into DDR2. Two 3-button pads, FM, PSG and the FM limiter
are in the menu. The picture is the VDP's 320x224 (a 256-wide mode sits on the left) scaled 3x on HDMI. What fpgagen leaves out stays
out: no six-button pad, no interlace, no shadow/highlight.

## Get it

The pipeline publishes `megadrive.cor` as the pre-release `megadrive-<sha8>` of every push to `main`
([releases](https://github.com/zdooder/trx64u-megadrive/releases)). Copy it to `cores/` on the USB stick or the SD card and start it from the MultiCore
host menu. `manifest.json` and `SHA256SUMS` beside it give its SHA-256.

The board's F5 Download list comes from the registry [`trx64-mc/registry`](https://github.com/trx64-mc/registry). A core is listed
there only from a full GitHub release (`v<x.y.z>`), after a one-time `python3 tools/register.py` ([docs/upstream/registry.md](docs/upstream/registry.md)).
=======
# core-example

A complete, working core for TRX64U MultiCore on the C64 Ultimate and the Ultimate 64 Elite II (XC7A50T), to try things out and to copy from.

It holds one core, `cores/example`: a test picture on HDMI and on the A/V port, its own menu app with one page that picks the picture, network and file access on
the USB stick and the SD card, and the way back to the host menu. Every file its bitstream is built from is in this repository; the build fetches nothing but the
SDK that `sdk.pin` names. Around the core: the pipeline (`.github/workflows/`, `ci/`), the local build, the recipes of a self-hosted and of a rented Vivado runner,
the release of the `.cor`, and the registry step.

Every core of TRX64U MultiCore from 0.4.x is a large core: one full bitstream of the FPGA with the host's top and your machine, started by the host menu and
returning to it ([ADR-0065 of MultiCore](https://github.com/Jondalar/TRX64U-MultiCore/blob/main/docs/adr/0065-large-cores-only-from-0-4.md)).

## Start a core of your own

Use [`trx64mc-cli`](https://github.com/trx64-mc/sdk-foundation#start-a-core-with-trx64mc-cli): `trx64mc-cli init` asks a few questions and writes a new project with a working starter core, the gateware blocks you
chose, the SDK pin and the scripts for lint, tests, build and package. The project is yours; it does not depend on this repository.

What `init` does not write is this repository's larger pipeline: Vivado on a runner, releases of the `.cor` for every push, the registry step. If you want it, copy it
from here ([docs/upstream/fork.md](docs/upstream/fork.md)).
>>>>>>> upstream/main

## Build the example

[BUILD.md](BUILD.md).

## Contribute

[CONTRIBUTING.md](CONTRIBUTING.md).

## Based on

A fork of [trx64-mc/core-example](https://github.com/trx64-mc/core-example). Its guides are in [docs/upstream/](docs/upstream/); this repository takes its
updates by merging its release tags ([docs/upstream/updates.md](docs/upstream/updates.md)).

```
tools/build_local.sh example
```

builds the bitstream, the app and `example.cor`, and prints WNS, the `.cor`'s size and SHA-256 ([docs/upstream/build-local.md](docs/upstream/build-local.md)).

## You already have a fork

A fork made before 2026-12-22 builds from `blocks.pin` and `blocks.lock`. It keeps working as it is. How to give it its own files:
[docs/upstream/updates.md](docs/upstream/updates.md).

## Publish

The pipeline's pre-release is a core's delivery ([docs/upstream/releases.md](docs/upstream/releases.md)). The board's F5 Download list comes from the registry
[`trx64-mc/registry`](https://github.com/trx64-mc/registry): one entry per core, which names a `.cor` of a full GitHub release by its SHA-256
([docs/upstream/registry.md](docs/upstream/registry.md)).

## The guides

| Guide | What it covers |
|---|---|
| [example-core.md](docs/upstream/example-core.md) | how the example core works, gateware and app |
| [core-guide.md](docs/upstream/core-guide.md) | building a core: the host's contract, the register window, the frame buffer, the app |
| [layout.md](docs/upstream/layout.md) | the tree, `trx64.toml`, `core.toml`, `stage.toml` |
| [build-local.md](docs/upstream/build-local.md) | bitstream, app and `.cor` on your machine |
| [fork.md](docs/upstream/fork.md) | take the pipeline into your repository: the files, the GitHub settings, the first run |
| [pipeline.md](docs/upstream/pipeline.md) | the pipeline's lanes and steps, what each Vivado host does |
| [runner-local.md](docs/upstream/runner-local.md), [runner-ephemeral.md](docs/upstream/runner-ephemeral.md) | Vivado on a self-hosted runner, on a rented server |
| [updates.md](docs/upstream/updates.md) | newer blocks and SDKs; moving an older fork |
| [releases.md](docs/upstream/releases.md) | the pre-release, its manifest, the cleanup |
| [registry.md](docs/upstream/registry.md) | the registry: register once, the check of every build, publishing on a tag |

Cores that use this pipeline: [amiga](https://github.com/trx64-mc/amiga), [c128](https://github.com/trx64-mc/c128) and the others in [trx64-mc](https://github.com/trx64-mc).

## Claude Code

`.claude/skills/multicore-core/` is the skill for building a core. `.claude/skills/c64u-gateware/` is the C64U gateware skill of TRX64U MultiCore (Artix-7, the board,
proven RTL and Vivado practice). Copy them into your repository if you want them.

## Licence

GPL-3.0 ([LICENSE](LICENSE)). Files copied from elsewhere keep their own notices ([LICENSING.md](LICENSING.md), [PROVENANCE.md](PROVENANCE.md)).
