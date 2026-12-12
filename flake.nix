# SPDX-License-Identifier: Unlicense

{
  description = "Development environment for vfetch";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs =
    { nixpkgs, ... }:
    let
      pkgs = nixpkgs.legacyPackages.x86_64-linux;
      devShell = pkgs.mkShell {
        NIX_ENFORCE_NO_NATIVE = "0";
        NIX_LDFLAGS = "-rpath ${pkgs.lib.makeLibraryPath [ pkgs.libpulseaudio ]}";

        CLANG = "${pkgs.llvmPackages.clang}/bin/clang";
        LLVM_AR = "${pkgs.llvmPackages.bintools}/bin/ar";
        LLD = "${pkgs.llvmPackages.bintools}/bin/ld.lld";
        VALGRIND = "${pkgs.valgrind}/bin/valgrind";
        IWYU_CPPFLAGS = "-idirafter ${pkgs.lib.getDev pkgs.stdenv.cc.libc}/include";
        SANITIZER_LDFLAGS = "-Wl,--push-state,--no-as-needed ${pkgs.lib.getLib pkgs.libpulseaudio}/lib/libpulse.so.0 -Wl,--pop-state";

        nativeBuildInputs = with pkgs; [
          clang-tools
          gnumake
          include-what-you-use
          pkg-config
          lua5_4
        ];

        buildInputs = [
          (pkgs.ffmpeg-headless.override {
            withAss = false;
            withHarfbuzz = false;
          })
        ];
      };
    in
    {
      devShells.x86_64-linux = {
        default = devShell;
        tsan = devShell;
      };
    };
}
