# slock

<img align="right" width="192px" src="./slock.svg" alt="slock Logo">

<a href="./LICENSE"><img src="https://img.shields.io/badge/license-MIT-green" alt="License"></a>
<a href="https://www.buymeacoffee.com/gabrielzschmitz" target="_blank"><img src="https://www.buymeacoffee.com/assets/img/custom_images/orange_img.png" alt="Buy Me A Coffee" style="height: 20px !important;width: 87px;" ></a>
<a href="https://github.com/gabrielzschmitz/slock"><img src="https://img.shields.io/github/stars/gabrielzschmitz/slock?style=social" alt="Give me a Star"></a>

slock (simple lock) is a lightweight and efficient display locker for X, a
custom build maintained by
[gabrielzschmitz](https://github.com/gabrielzschmitz), incorporating patches
and configuration changes, with a focus on simplicity, security, reliability,
and a minimal locking experience.

---

## Features

- Minimal and lightweight display locker
- Blurred and optionally pixelated desktop background
- Configurable dark filter over the captured background
- Centered custom GZS logo with per-segment HSL lightness
- State colors for input, failed attempts, CapsLock, and Backspace
- Alternating input and CapsLock colors after failed attempts
- Media, volume, and brightness key commands while locked
- Xresources configuration for colors, blur, and pixelation
- Multi-monitor support with Xinerama and RandR
- Nix flake, Nix package, and development shell included

---

## Build & Install

<details open>
<summary><b>With Make</b></summary>

```sh
cd src/
make
sudo make install
```

</details>

<details>
<summary><b>With Nix flakes</b></summary>

Build the package and enter the development shell:

```sh
nix build
nix develop
```

**Install on NixOS**

Add the flake input:

```nix
inputs.slock.url = "github:gabrielzschmitz/slock";
```

Add the package to your NixOS configuration:

```nix
environment.systemPackages = [
  inputs.slock.packages.${pkgs.system}.default
];
```

Rebuild:

```sh
sudo nixos-rebuild switch --flake .#nixos
```

</details>

<details>
<summary><b>With Nix (`default.nix`)</b></summary>

Build the package:

```sh
nix-build -A slock
```

**Install on NixOS**

```nix
environment.systemPackages = [
  (pkgs.callPackage /path/to/slock/default.nix {})
];
```

Replace `/path/to/slock` with the path to your local clone, then rebuild:

```sh
sudo nixos-rebuild switch
```

</details>

---

## Patches

This build includes the following patches:

- [dwm logo and blurscreen](https://tools.suckless.org/slock/patches/dwmlogoandblurscreen/)
- [alternate colors](https://tools.suckless.org/slock/patches/alternate-colors/)
- [caps color](https://tools.suckless.org/slock/patches/capscolor/)
- [media keys](https://tools.suckless.org/slock/patches/mediakeys/)
- [quick cancel](https://tools.suckless.org/slock/patches/quickcancel/)
- [Xresources](https://tools.suckless.org/slock/patches/xresources/)

All patch files are available in [`src/patches/`](./src/patches/).

---

## Configuration

The program can be customized through `src/config.def.h` and `src/config.mk`.

After changing the configuration, rebuild slock:

```sh
cd src/
make clean
make
```

### Xresources (`xrdb`)

The Xresources patch loads colors and blur/pixelation settings at startup.
Colors apply to the centered GZS custom logo on the blurred screen;
`slock.background` is the fallback screen background when the blurred
screenshot is unavailable.

Each logo rectangle in `src/config.def.h` sets a subtle HSL lightness offset
from the active logo color. The glyphs map to `█ = 0`, `▓ = -8`, `▒ = -16`, and
`░ = -24`; hue and saturation stay unchanged.

Set `slock.dark_filter` from `0` (off) to `255` (black overlay). The filter
applies after blur and pixelation.

Add your preferred colors to `~/.Xresources`:

```xresources
! Fallback background
slock.background:    #abb2bf

! Logo color after initialization
slock.init:          #14171c

! Logo colors during input (swapped after each failed attempt)
slock.input:         #49919a
slock.input_alt:     #56b6c2

! Logo color on wrong password
slock.failed:        #be5046

! Logo colors for Backspace and Alt+Backspace
slock.backspace:     #7560d3
slock.backspace_alt: #8677cf

! Logo colors when CapsLock is on (swapped after each failed attempt)
slock.caps:          #4889be
slock.caps_alt:      #61afef

! Blur toggle (0 or 1) and radius
slock.blur:        1
slock.blur_radius: 5

! Pixelation toggle (0 or 1) and block size
slock.pixelation: 0
slock.pixel_size: 8

! Background darkening: 0 (off) to 255 (black)
slock.dark_filter: 48
```

Load the settings with `xrdb`:

```sh
xrdb -merge ~/.Xresources
```

---

## License

This project is licensed under the MIT License. See the [LICENSE](./LICENSE)
file for details.
