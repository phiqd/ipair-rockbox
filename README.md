# iPair for Rockbox

Control an **iPair** or **iPair Pro** Bluetooth adapter on the screen of an iPod running [Rockbox](https://www.rockbox.org).

[Tiếng Việt](#tiếng-việt)

<img src="screenshots/ipod.png" width="230" alt="iPod with an iPair adapter and the iPair plugin on its screen">

| | | |
|---|---|---|
| ![No iPair yet](screenshots/plug.png) | ![iPair found](screenshots/found.png) | ![iPair Pro found](screenshots/found-pro.png) |
| ![Main menu](screenshots/menu.png) | ![iPair](screenshots/home.png) | ![Sound](screenshots/sound.png) |
| ![Band frequency](screenshots/frequency.png) | ![Find devices](screenshots/find.png) | ![Dark look](screenshots/dark.png) |

## What it does

- Shows whether an iPair or an iPair Pro is plugged in
- Find, connect and forget Bluetooth headphones and speakers
- Sound styles, a 5-band equalizer with adjustable frequencies, fuller sound at low volume
- Volume in step with the click wheel, auto-off timer
- Uses the language, font and colours set in Rockbox. 18 languages, English for all others

The plugin opens from **Bluetooth** in the main menu. Sound settings and telling iPair from iPair Pro need iPair firmware 2.15.0 or later.

## Download

Get the zip for your iPod from [Releases](https://github.com/phiqd/ipair-rockbox/releases/latest). The iPod needs the Rockbox bootloader first, see [Rockbox Utility](https://www.rockbox.org/wiki/RockboxUtility).

Unpack the zip to the root of the iPod and let it overwrite files in `.rockbox`. Do not delete the old `.rockbox` folder: your settings are in it. In the macOS Finder choose **Merge**, not Replace. Then restart the iPod.

The zip holds a complete Rockbox (development version 3a299f5 with the iPair changes), so it replaces the Rockbox on your iPod. Music, playlists, themes and settings stay.

## iPods

| Target | iPod |
|---|---|
| `ipodvideo` | video (5G, 5.5G) |
| `ipod6g` | classic (6G, 6.5G, 7G) |
| `ipodcolor` | photo, color |
| `ipod4g` | 4G, greyscale |
| `ipodmini1g`, `ipodmini2g` | mini |
| `ipodnano1g`, `ipodnano2g`, `ipodnano3g` | nano 1G, 2G, 3G |

Status: version 2.3 works on real hardware, but not every iPod model has been tried. Reports are welcome.

## Build

You need the [Rockbox build tools](https://www.rockbox.org/wiki/HowToCompile) and the ARM compiler, which Rockbox installs with `tools/rockboxdev.sh` (choose `a`).

```sh
git clone https://github.com/Rockbox/rockbox.git
git -C rockbox checkout 3a299f5
./apply.sh rockbox
./build.sh rockbox ipodvideo
```

Unpack `rockbox/build-ipodvideo/rockbox-full.zip` to the root of the iPod. The iPod needs the Rockbox bootloader, see [Rockbox Utility](https://www.rockbox.org/wiki/RockboxUtility).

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

## License

GNU General Public License, version 2 or later, like Rockbox. See [COPYING](COPYING). Some icons come from Lucide and Feather, see [THIRD_PARTY.md](THIRD_PARTY.md).

iPod is a trademark of Apple Inc. This project is not affiliated with Apple or the Rockbox project.

---

## Tiếng Việt

Plugin để điều khiển **iPair** và **iPair Pro** ngay trên màn hình iPod chạy Rockbox: tìm và chọn tai nghe, loa; chọn kiểu âm, chỉnh 5 cột; hẹn giờ tự tắt. Mở ở mục **Bluetooth** trong menu chính.

**Tải về:** lấy file zip đúng đời iPod ở trang [Releases](https://github.com/phiqd/ipair-rockbox/releases/latest). iPod phải cài sẵn bootloader Rockbox. Giải nén vào gốc ổ iPod và chép đè thư mục `.rockbox`, đừng xóa thư mục cũ vì cài đặt nằm trong đó. Trên máy Mac chọn **Merge** (gộp), không chọn Replace. Chép xong thì khởi động lại iPod.

Bộ này có cả Rockbox (bản dev 3a299f5) nên sẽ thay bản Rockbox đang có trên iPod. Nhạc, playlist, theme và cài đặt vẫn giữ.

Cách build: cài bộ công cụ của Rockbox, rồi chạy 4 lệnh ở phần [Build](#build). Đổi `ipodvideo` thành đời iPod của bạn theo bảng ở trên. Giải nén file `rockbox-full.zip` vào gốc ổ iPod.

Bản 2.3 đã chạy được trên máy thật, nhưng chưa thử hết các đời iPod. Chỉnh âm thanh và nhận ra iPair hay iPair Pro cần firmware iPair từ 2.15.0.

Giấy phép: GPL phiên bản 2 trở lên, giống Rockbox.
