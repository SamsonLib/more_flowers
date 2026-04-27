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
        deps = with pkgs; [
          cargo
          rustc
          rustfmt
          cmake
          rust-analyzer
          libxkbcommon
          wayland
          xorg.libX11
          xorg.libXcursor
          xorg.libXrandr
          xorg.libXi
          alsa-lib
          fontconfig
          freetype
          shaderc
          directx-shader-compiler
          pkg-config
          cmake
          lld
          libGL
          vulkan-headers
          vulkan-loader
          vulkan-tools
          vulkan-tools-lunarg
          vulkan-extension-layer
          vulkan-validation-layers
          wasm
          wasm-tools
          wgsl-analyzer
          wasm-bindgen-cli
          wasmserve
          # wabt
          wasm-pack
        ];
      in
      {
        devShells.default = pkgs.mkShell {
          name = "flowers_gpu";

          packages = deps;
          shellHook = ''
            export LD_LIBRARY_PATH="$LD_LIBRARY_PATH:${builtins.toString (pkgs.lib.makeLibraryPath deps)}";
            echo "Flowers GPU dev shell ready!"
          '';
        };
      }
    );
}
