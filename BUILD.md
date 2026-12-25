# Building from source

You need the [Rockbox build tools](https://www.rockbox.org/wiki/HowToCompile) and the ARM compiler, which Rockbox installs with `tools/rockboxdev.sh` (choose `a`).

```sh
git clone https://github.com/Rockbox/rockbox.git
git -C rockbox checkout 3a299f5
./apply.sh rockbox
./build.sh rockbox ipodvideo
```

Unpack `rockbox/build-ipodvideo/rockbox-full.zip` to the root of the iPod. The iPod needs the Rockbox bootloader, see [the install guide](README.md#install).

## Files

| Path | What |
|---|---|
| `src/apps/plugins/ipair.c` | The plugin |
| `src/apps/iap/iap-lingo-plab.c` | The message channel to the adapter, in the Rockbox core |
| `src/apps/iap/iap-plab-fake.c` | A simulated iPair, for the Rockbox simulator |
| `rockbox.patch` | Changes to existing Rockbox files |
| `tools/lang/mklang.py` | All texts. Edit them here, then run `mklang.py <rockbox source dir>` |
| `tools/art/mkart.py` | Makes the icons and product pictures in `ipair_art.h` |
| `tools/sim/run.sh` | Drives the simulator and saves screenshots |

To try it without an iPod, configure a Rockbox simulator build, add `#define PLAB_FAKE_DONGLE` to its `autoconf.h` and build it.

The messages between iPod and iPair are listed at the top of `ipair.c`. `PROTOCOL_ROCKBOX.md`, named in some comments, is an internal document and is not part of this repository.
