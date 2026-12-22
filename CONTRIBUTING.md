# Contributing to core-example

What you learn about the pipeline, the tools, the guides or the example is welcome here by pull request.

- Open an issue first for anything larger than a fix, then a pull request against `main`.
- A fix of a gateware block or of the SDK belongs into [trx64-mc/sdk-foundation](https://github.com/trx64-mc/sdk-foundation), where every core can take it from;
  the files here are copies (`trx64.sources.toml` and `cores/example/trx64.sources.toml` name the originals).
- A pull request runs on GitHub's runners only: lint, the app, the `.cor` with a published bitstream, the emulator round.
- Never commit a ROM, a disk image, a Kickstart, firmware or any file you may not distribute.
- Commits in English, small, one change each.

By sending a pull request you license your contribution under the GPL-3.0 ([LICENSING.md](LICENSING.md)).
