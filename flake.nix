{
  description = "eigen-quadprog is a c++ wrapper around the fortran's quadprog solver";

  inputs.mc-rtc-nix.url = "github:mc-rtc/nixpkgs";

  outputs =
    inputs:
    inputs.mc-rtc-nix.lib.mkFlakoboros inputs (
      { lib, ... }:
      let
        cppStandards = [
          "17"
          "20"
        ];
        mkCppOverlay = std: _final: prev: {
          eigen-quadprog = prev.eigen-quadprog.overrideAttrs {
            cmakeFlags = prev.eigen-quadprog.cmakeFlags ++ [ "-DCMAKE_CXX_STANDARD=${std}" ];
          };
        };
      in
      {
        overrideAttrs.eigen-quadprog =
          { drv-prev, pkgs-final, ... }:
          {
            src = lib.cleanSource ./.;
            buildInputs = (drv-prev.buildInputs or [ ]) ++ [ pkgs-final.jrl-cmakemodulesv2 ];
            nativeBuildInputs =
              (drv-prev.nativeBuildInputs or [ ])
              ++ (with pkgs-final; [
                boost
                cmake
                doxygen
                graphviz
                jrl-cmakemodulesv2
              ]);
            outputs = [
              "out"
              "doc"
            ];
            cmakeFlags = (drv-prev.cmakeFlags or [ ]) ++ [
              (lib.cmakeBool "BUILD_TESTING" true)
              (lib.cmakeBool "BUILD_DOCUMENTATION" true)
              (lib.cmakeBool "INSTALL_DOCUMENTATION" true)
            ];
            doCheck = true;
            dontWrapQtApps = true;
          };
        extends = lib.foldl' (acc: std: acc // { "cpp${std}" = mkCppOverlay std; }) { } cppStandards;
      }
    );
}
