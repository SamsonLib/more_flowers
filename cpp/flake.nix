{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs =
    {
      self,
      nixpkgs,
      flake-utils,
    }:
    flake-utils.lib.eachDefaultSystem (
      system:
      let
        pkgs = import nixpkgs { inherit system; };
      in
      {
        devShells.default = pkgs.mkShell {
          name = "flowers";

          packages = with pkgs; [
            # Build tools
            gcc
            gnumake
            cmake
            pkg-config
            ccache
            bear

            gdb
            lldb

            clang
            clang-tools
            # clangd

            raylib
            raygui
            glfw
            libGL
            xorg.libX11
            xorg.libXrandr
            xorg.libXinerama
            xorg.libXcursor
            xorg.libXi

            package-version-server
          ];

          shellHook = ''
            export CC=gcc
            export CXX=g++
            export CMAKE_EXPORT_COMPILE_COMMANDS=ON
            export CCACHE_DIR=$PWD/.ccache
            export PATH=${pkgs.ccache}/bin:$PATH
            export PATH="${pkgs.clang-tools}/bin:$PATH"

            echo "C++ + raylib development shell"
            echo "Compiler: $(g++ --version | head -n1)"
            echo "clangd: $(clangd --version | head -n1)"
          '';
        };
      }
    );
}
