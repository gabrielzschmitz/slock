{
  lib,
  stdenv,
  libX11,
  libXext,
  libXinerama,
  libXrandr,
  imlib2,
  libxcrypt,
  pkg-config,
}:

stdenv.mkDerivation {
  pname = "slock";
  version = "1.7";

  src = ./src;

  nativeBuildInputs = [ pkg-config ];

  buildInputs = [
    libX11
    libXext
    libXinerama
    libXrandr
    imlib2
    libxcrypt
  ];

  makeFlags = [
    "ICONPATH=${placeholder "out"}/share/icons/hicolor/256x256/apps/slock.png"
  ];

  installPhase = ''
    runHook preInstall

    mkdir -p $out/bin
    cp slock $out/bin/
    chmod 755 $out/bin/slock

    mkdir -p $out/share/man/man1
    sed "s/VERSION/$version/g" < slock.1 > $out/share/man/man1/slock.1
    chmod 644 $out/share/man/man1/slock.1

    mkdir -p $out/share/icons/hicolor/256x256/apps
    cp slock.png $out/share/icons/hicolor/256x256/apps/slock.png

    runHook postInstall
  '';

  meta = {
    mainProgram = "slock";
    description = "Custom build of the suckless X display locker by gabrielzschmitz";
    longDescription = ''
      slock (simple lock) is a lightweight and efficient display locker for X,
      commonly used to lock the screen after inactivity. This package provides
      a custom build maintained by gabrielzschmitz, incorporating patches and
      configuration changes.
    '';
    homepage = "https://github.com/gabrielzschmitz/slock";
    license = lib.licenses.mit;
    maintainers = with lib.maintainers; [ gabrielzschmitz ];
    platforms = lib.platforms.linux;
  };
}
