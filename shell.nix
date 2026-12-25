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
    libX11
    libXext
    libXinerama
    libXrandr
    imlib2
    libxcrypt
  ];
}
