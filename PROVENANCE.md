# Provenance of Mega Drive

Where the files of [zdooder/trx64u-megadrive](https://github.com/zdooder/trx64u-megadrive) come from.

| Path | Source |
|---|---|
| `cores/megadrive/` | this repository, started from `cores/example/` of [Jondalar/TRX64U-MC-CoreExample](https://github.com/Jondalar/TRX64U-MC-CoreExample) by `tools/new_core.py` |
| `cores/megadrive/rtl/fpgagen/` except the four files below | [robinsonb5/fpgagen](https://github.com/robinsonb5/fpgagen) commit `1ed62e4853b7f1a81c7885295fc44257b1ec70b2` (Gregory Estrade's sources, as that tree carries them). Its `jt12` submodule is `bff2df464cdc825493e4700abce5e125df84f292`. `md_machine.vhd` is `virtual_toplevel.vhd` with the board, the OSD and the SDRAM controller removed. `vdp.vhd` gains `PIX_CE` and `H40_MODE`. `gen_fm.vhd` is kept and not instantiated |
| `cores/megadrive/rtl/fpgagen/zram.vhd`, `vdp_colinfo.vhd`, `vdp_objinfo.vhd`, `md_mem.vhd` | written here. Same ports as the Altera and Chameleon parts they stand in for; those parts are not in this repository |
| `cores/megadrive/rtl/jt12/` | [jotego/jt12](https://github.com/jotego/jt12) commit `bff2df464cdc825493e4700abce5e125df84f292`, every `hdl/*.v` of that commit. `lut.vh` and `jt12_mmr_sim.vh` sit beside them for `` `include ``; the simulation include is empty unless `SIMULATION` is set |
| everything `ci/upstream.toml` gives to upstream | [Jondalar/TRX64U-MC-CoreExample](https://github.com/Jondalar/TRX64U-MC-CoreExample); each folder's `FROM` names its own source, commit and edits |

# Provenance of core-example
Where the files of core-example come from. Each copied folder has a `FROM` with its source, commit, files and edits.

| Path | Source |
|---|---|
| `host/`, `cores/common/`, `vendor/`, `contract/`, `tools/vivado_lib.tcl` | copies of gateware blocks of [trx64-mc/sdk-foundation](https://github.com/trx64-mc/sdk-foundation) (kit-0.1.0); `trx64.sources.toml` and `cores/example/trx64.sources.toml` name block, original path and SHA-256 of every file. `vendor/gideon/`: Gideon Zweijtzer's [1541ultimate](https://github.com/GideonZ/1541ultimate); `vendor/icepi/` and `host/hdmi_enc/`: [hdl-util/hdmi](https://github.com/hdl-util/hdmi) |
| `ci/code_hash.py`, `ci/codehash-requirements.txt`, `ci/install_codehash.sh`, `ci/emu_kit.sh`, `ci/ue2emu.sh`, `tools/ue2emu_core.py`, `tests/coreapp/emu/`, `docs/upstream/multicore/`, `.claude/skills/c64u-gateware/` | TRX64U MultiCore (`ci/FROM`, `tools/FROM`, ...) |
| `ci/ephemeral/` | the Kawari core (Jondalar/TRX64-Ultimate-Kawari) and TRX64-Ultimate (`snapshot.sh`): `ci/ephemeral/FROM` |
| `vivado/` | the Kawari core's recipe of the `vivado-env` image: `vivado/FROM` |
| `cores/example/` | written here after MultiCore's `ddt_novic` (frame writer) and its large cores (`vc20`, `pet`) |
| the pipeline (`.github/workflows/`, `ci/*.py`, `ci/lane.sh`, `ci/lint.sh`) | written here in the form of the Kawari core's pipeline (D4) |
| the SDK | not in git: `sdk.pin` names the release of TRX64U MultiCore and its SHA-256 |
| the build, simulation and emulator images | not in git: `ci/images.env` names them by digest |

<!-- List here every file of cores/megadrive/ that came from elsewhere: source, commit or version, licence, edits. -->

No ROM, disk image or firmware image is in this repository or in a `.cor` it publishes.
=======
No ROM image file, disk image, Kickstart or firmware image is in this repository or in a `.cor` it publishes. One exception in
content: the host overlay's 8x8 font `host/mem/ovl_font8.mem` (from the foundation's block `host-platform/large-core-host`) is made from Gideon's GPL-3 `char_generator_rom_pkg.vhd` and holds
the glyphs of the C64 character set as hex text (MultiCore's `PROVENANCE.md` has the same row; licence in `LICENSING.md`).
