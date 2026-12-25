# iPair for Rockbox

Control an **iPair** or **iPair Pro** Bluetooth adapter on the screen of an iPod running [Rockbox](https://www.rockbox.org).

**[Install](#install)** · **[Cài đặt (tiếng Việt)](#tiếng-việt)**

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

## Install

The iPod needs Rockbox first. If it has none yet, install it with [Rockbox Utility](https://www.rockbox.org/wiki/RockboxUtility).

<a name="download"></a>

1. **Download** the zip for your iPod from the table below.

2. **Unzip it.** On Windows, right-click it and choose **Extract All**, then **Extract**. Inside is a folder named `.rockbox`.

   <img src="screenshots/install-unzip.png" width="760" alt="Right-click the zip and choose Extract All">

3. **Copy the `.rockbox` folder** to the iPod drive and let it replace the files there. Do not delete the old `.rockbox` folder, your settings are in it.

   <img src="screenshots/install-copy.png" width="760" alt="Copy the .rockbox folder to the iPod drive and replace the files">

4. Eject the iPod, unplug it and restart it: hold **MENU** and the **center button** until it starts again. Then open **Bluetooth** in the main menu.

On a Mac, press <kbd>⌘</kbd> <kbd>⇧</kbd> <kbd>.</kbd> in Finder to see the folder, and choose **Merge** when you copy it, not Replace.

| iPod | Download |
|---|---|
| video (5G, 5.5G) | [ipodvideo](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodvideo.zip) |
| classic (6G, 6.5G, 7G) | [ipod6g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipod6g.zip) |
| photo, color | [ipodcolor](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodcolor.zip) |
| 4G, greyscale | [ipod4g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipod4g.zip) |
| mini 1G | [ipodmini1g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodmini1g.zip) |
| mini 2G | [ipodmini2g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodmini2g.zip) |
| nano 1G | [ipodnano1g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodnano1g.zip) |
| nano 2G | [ipodnano2g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodnano2g.zip) |
| nano 3G (experimental) | [ipodnano3g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodnano3g.zip) |

The zip holds a complete Rockbox (development version 3a299f5 with the iPair changes), so it replaces the Rockbox on your iPod. Music, playlists, themes and settings stay.

Version 2.3 works on real hardware, but not every iPod model has been tried. Reports are welcome.

## License

GNU General Public License, version 2 or later, like Rockbox. See [COPYING](COPYING). Some icons come from Lucide and Feather, see [THIRD_PARTY.md](THIRD_PARTY.md). Source code notes: [BUILD.md](BUILD.md).

iPod is a trademark of Apple Inc. This project is not affiliated with Apple or the Rockbox project.

---

## Tiếng Việt

Plugin để điều khiển **iPair** và **iPair Pro** ngay trên màn hình iPod chạy Rockbox: tìm và chọn tai nghe, loa; chọn kiểu âm, chỉnh 5 cột; hẹn giờ tự tắt.

iPod phải có sẵn Rockbox. Nếu chưa có thì cài bằng [Rockbox Utility](https://www.rockbox.org/wiki/RockboxUtility) trước.

1. **Tải** file zip đúng đời iPod trong bảng bên dưới.

2. **Giải nén.** Trên Windows, bấm chuột phải và chọn **Extract All** (Giải nén tất cả), rồi bấm **Extract**. Bên trong có thư mục `.rockbox`.

   <img src="screenshots/install-unzip.png" width="760" alt="Bấm chuột phải vào file zip và chọn Extract All">

3. **Chép thư mục `.rockbox`** vào ổ iPod và chọn **Replace the files in the destination** (thay thế). Đừng xóa thư mục `.rockbox` cũ, vì cài đặt của bạn nằm trong đó.

   <img src="screenshots/install-copy.png" width="760" alt="Chép thư mục .rockbox vào ổ iPod và chọn thay thế">

4. Ngắt iPod, rút cáp rồi khởi động lại: giữ **MENU** và **nút giữa** cho tới khi máy chạy lại. Sau đó mở **Bluetooth** trong menu chính.

Trên máy Mac, bấm <kbd>⌘</kbd> <kbd>⇧</kbd> <kbd>.</kbd> trong Finder để thấy thư mục, và khi chép chọn **Merge** (gộp), không chọn Replace.

| iPod | Tải về |
|---|---|
| video (5G, 5.5G) | [ipodvideo](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodvideo.zip) |
| classic (6G, 6.5G, 7G) | [ipod6g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipod6g.zip) |
| photo, color (màn màu) | [ipodcolor](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodcolor.zip) |
| 4G, màn đen trắng | [ipod4g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipod4g.zip) |
| mini 1G | [ipodmini1g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodmini1g.zip) |
| mini 2G | [ipodmini2g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodmini2g.zip) |
| nano 1G | [ipodnano1g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodnano1g.zip) |
| nano 2G | [ipodnano2g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodnano2g.zip) |
| nano 3G (thử nghiệm) | [ipodnano3g](https://github.com/phiqd/ipair-rockbox/releases/latest/download/iPair_Rockbox_ipodnano3g.zip) |

File zip có cả Rockbox (bản dev 3a299f5 kèm phần iPair) nên sẽ thay bản Rockbox đang có trên iPod. Nhạc, playlist, theme và cài đặt vẫn giữ.

Bản 2.3 đã chạy được trên máy thật, nhưng chưa thử hết các đời iPod. Chỉnh âm thanh và nhận ra iPair hay iPair Pro cần firmware iPair từ 2.15.0.

Giấy phép: GPL phiên bản 2 trở lên, giống Rockbox.
