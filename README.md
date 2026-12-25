# slock

<img align="right" width="192px" src="./slock.svg" alt="slock Logo">

<a href="./LICENSE"><img src="https://img.shields.io/badge/license-MIT-green" alt="License"></a>
<a href="https://www.buymeacoffee.com/gabrielzschmitz" target="_blank"><img src="https://www.buymeacoffee.com/assets/img/custom_images/orange_img.png" alt="Buy Me A Coffee" style="height: 20px !important;width: 87px;" ></a>
<a href="https://github.com/gabrielzschmitz/slock"><img src="https://img.shields.io/github/stars/gabrielzschmitz/slock?style=social" alt="Give me a Star"></a>

slock (simple lock) is a lightweight and efficient display locker for X,
configuration changes. custom build maintained by
[gabrielzschmitz](https://github.com/gabrielzschmitz), incorporating patches
and configuration changes.

---

## Features

- Minimal and lightweight display locker
- Xresources support for dynamic configuration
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

<!--  - [center](https://tools.suckless.org/slock/patches/center/) -->
<!--  - [slock padding](https://tools.suckless.org/slock/patches/dmenupadding/) -->
<!--  - [fuzzy highlight](https://tools.suckless.org/slock/patches/fuzzyhighlight/) -->
<!--  - [fuzzy match](https://tools.suckless.org/slock/patches/fuzzymatch/) -->
<!--  - [line height](https://tools.suckless.org/slock/patches/line-height/) -->
<!--  - [lines below prompt and full width](https://tools.suckless.org/slock/patches/lines-below-prompt/) -->
<!--  - [managed](https://tools.suckless.org/slock/patches/managed/) -->
<!--  - [mouse support and motion](https://tools.suckless.org/slock/patches/mouse-support/) -->
<!--  - [numbers](https://tools.suckless.org/slock/patches/numbers) -->
<!--  - [password](https://tools.suckless.org/slock/patches/password) -->
<!--  - [Xresources](https://tools.suckless.org/slock/patches/xresources) -->

All patch files are available in [`src/patches/`](./src/patches/).

---

## Configuration

The program can be customized through `src/config.def.h` and `src/config.mk`.

After changing the configuration, rebuild the terminal:

```sh
cd src/
make clean
make
```

<!--  ### Xresources (`xrdb`) -->

<!--  The Xresources patch allows supported program settings to be configured -->
<!--  through Xresources instead of hardcoding them in `config.def.h`. -->

<!--  Add your preferred settings to `~/.Xresources`, for example: -->

<!--  ```xresources -->
<!--  ! Slock options -->
<!--  slock.font:          SFMono Nerd Font:antialias=true:autohint=true:pixelsize=20 -->
<!--  ! slock.prompt:        PROMPT -->
<!--  slock.topbar:        1 -->
<!--  slock.lines:         8 -->

<!--  ! Slock colors -->
<!--  slock.background:    #14171c -->
<!--  slock.foreground:    #abb2bf -->
<!--  slock.backgroundSel: #61afef -->
<!--  slock.foregroundSel: #14171c -->
<!--  slock.backgroundOut: #56b6c2 -->
<!--  slock.foregroundOut: #181b21 -->
<!--  slock.backgroundNormHighlight: #14171c -->
<!--  slock.foregroundNormHighlight: #d19a66 -->
<!--  slock.backgroundSelHighlight:  #61afef -->
<!--  slock.foregroundSelHighlight:  #d19a66 -->
<!--  ``` -->

<!--  Load the settings with `xrdb`: -->

<!--  ```sh -->
<!--  xrdb -merge ~/.Xresources -->
<!--  ``` -->

---

## License

This project is licensed under the MIT License. See the [LICENSE](./LICENSE)
file for details.
