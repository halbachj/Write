{
  lib,
  pkgs,
  src,
  version,
  generateResources,
}:
pkgs.stdenv.mkDerivation ({
  pname = "write";
  inherit version src;

  nativeBuildInputs = with pkgs; [
    gnumake
    binutils
    pkg-config
    patchelf
    xxd
    gzip
    unzip
    python3 # embed.py
  ];
  buildInputs = with pkgs; [
    SDL2
    # nixpkgs SDL2 is sdl2-compat, which dlopens the real SDL3 at runtime.
    sdl3
    libX11
    libXi
    libGL
    giac
  ];

  dontConfigure = true;

  # installPhase sets an explicit RUNPATH that includes dlopen-only
  # dependencies (SDL3, libGL); keep fixup from shrinking it away.
  dontPatchELF = true;

  # The nixpkgs cc wrapper enforces -Werror=format-security by default; the
  # vendored ulib/usvg headers contain a PLATFORM_LOG macro that trips it
  # under -Wall. Kept identical to the flake dev shells so `make` in
  # `nix develop` matches `nix build`.
  NIX_CFLAGS_COMPILE = [
    "-Wno-format-security"
    "-Wno-error=format-security"
  ];
  hardeningDisable = [ "format" ];

  preBuild = generateResources;

  buildPhase = ''
    runHook preBuild
    cd syncscribble
    # USE_SYSTEM_SDL=1: build against the nixpkgs SDL2 instead of the
    # historical SDL fork (its Makefile hard-codes /usr/include paths for
    # dbus/ibus/glib that do not exist on NixOS). `real_tgz` strips the binary
    # and bundles the runtime resources (fonts, Intro.svg, .desktop, icon)
    # into syncscribble/Release/write*.tar.gz.
    make DEBUG=0 USE_SYSTEM_SDL=1 real_tgz
    cd ..
  '';

  installPhase = ''
    runHook preInstall

    mkdir -p "$out/lib/write" "$out/bin" \
      "$out/share/applications" "$out/share/icons/hicolor/144x144/apps"

    tgz=$(ls syncscribble/Release/write*.tar.gz 2>/dev/null || true)
    if [ -z "$tgz" ] || [ ! -f "$tgz" ]; then
      echo "Expected release tarball not found (saw: $tgz)" >&2
      find syncscribble -maxdepth 4 -name '*.tar.gz' >&2 2>/dev/null || true
      exit 1
    fi

    tar -xzf "$tgz" -C "$out/lib/write"

    # The tarball contains a single Write/ directory; flatten it so the
    # executable and its resources share one directory (SDL_GetBasePath()).
    # Rename the dir first: it contains a file also named `Write`, which
    # would collide with the directory during a direct mv.
    if [ -d "$out/lib/write/Write" ]; then
      mv "$out/lib/write/Write" "$out/lib/write/.bundle"
      mv "$out/lib/write/.bundle"/* "$out/lib/write/"
      rmdir "$out/lib/write/.bundle"
    fi
    chmod +x "$out/lib/write/Write"

    # On NixOS there is no ldconfig — embed a runpath so the binary finds
    # libSDL2 / libX11 / libXi / libGL, and so sdl2-compat can dlopen SDL3.
    patchelf --set-rpath '${
      lib.makeLibraryPath [
        pkgs.SDL2
        pkgs.sdl3
        pkgs.libX11
        pkgs.libXi
        pkgs.libGL
        pkgs.giac
        pkgs.stdenv.cc.cc.lib
      ]
    }' "$out/lib/write/Write"

    # bin/write is a symlink to the real executable, so /proc/self/exe still
    # resolves into lib/write and resources are found next to the binary.
    ln -sfn "$out/lib/write/Write" "$out/bin/write"

    # Desktop entry: point Exec at the installed launcher and use the
    # installed icon name.
    sed \
      -e "s|^Exec=.*|Exec=$out/bin/write|" \
      -e "s|^Icon=.*|Icon=write|" \
      "$out/lib/write/Write.desktop" > "$out/share/applications/write.desktop"
    chmod 644 "$out/share/applications/write.desktop"

    install -m 644 "$out/lib/write/Write144x144.png" \
      "$out/share/icons/hicolor/144x144/apps/write.png"

    runHook postInstall
  '';

  meta = with lib; {
    description = "Cross-platform handwritten notes application by Stylus Labs (Linux build)";
    homepage = "https://github.com/styluslabs/Write";
    # license of the app proper is AGPL-3.0
    license = licenses.agpl3Plus;
    platforms = [
      "x86_64-linux"
      "aarch64-linux"
    ];
    mainProgram = "write";
    maintainers = [ ];
  };
})
