{
  pkgs ? import <nixpkgs> { },
}:

pkgs.mkShell {
  name = "slock-dev";

  nativeBuildInputs = with pkgs; [
    pkg-config
    gnumake
    gcc
    bear
    clang-tools
  ];

  buildInputs = with pkgs; [
    fontconfig
    freetype
    libX11
    imlib2
    libXinerama
    libXrandr
    libX11
    libXext
    libXft
    zlib
    libxcrypt
  ];
}
