# OSS CAD Suite

The gateware (the designs for the iCE40 FPGA, field-programmable gate
array) uses the OSS CAD Suite of YosysHQ.  One archive holds all the tools:

| Tool            | Job                                                    |
|-----------------|--------------------------------------------------------|
| `yosys`         | synthesizes the Verilog into a netlist                 |
| `nextpnr-ice40` | places and routes the netlist                          |
| `icepack`       | makes the bitstream                                    |
| `icesprog`      | writes the bitstream to the iCESugar board             |
| `verilator`     | converts Verilog into C++ models for the host tests    |

The file `tools/oss-cad-suite-version` holds the release date that the
build requires, for example `20261128`.  Configuration fails when the
`VERSION` file of the installed suite holds another date.

## Install the suite

1. Download `oss-cad-suite-linux-x64-<date>.tgz` for the date in
   `tools/oss-cad-suite-version` from
   <https://github.com/YosysHQ/oss-cad-suite-build/releases>.
2. Compare the SHA-256 checksum of the archive with the digest on the
   release page:

   ```sh
   sha256sum oss-cad-suite-linux-x64-<date>.tgz
   ```

3. Extract the archive into `~/opt`:

   ```sh
   tar -xzf oss-cad-suite-linux-x64-<date>.tgz -C ~/opt
   ```

The extracted suite uses approximately 2.4 GiB.  Do not source its
`environment` file.  The build calls the tools in `~/opt/oss-cad-suite/bin`
directly.  To use another directory, set the cache variable
`OSS_CAD_SUITE_PATH`:

```sh
cmake -B build -DOSS_CAD_SUITE_PATH=/path/to/oss-cad-suite
```

Without the suite, the build skips the iCE40 projects and the gateware
tests, and shows a warning.  The other tests and firmware continue to
build.

## Let icesprog open the board without sudo

`icesprog` uses the USB (Universal Serial Bus) debugger of the iCESugar.
Without a `udev` rule, only `root` can open the debugger.  Install the
rule of the board vendor once:

```sh
curl -LO https://raw.githubusercontent.com/wuxx/icesugar/master/tools/src/60-icesugar.rules
sudo cp 60-icesugar.rules /etc/udev/rules.d/
sudo udevadm control --reload
```

Then disconnect the board and connect it again.

## Change to a new release

1. Install the new release as above, in a new directory.
2. Write its date in `tools/oss-cad-suite-version`.
3. Configure a new build directory, or remove the cache entry:
   `cmake -B build -UOSS_CAD_SUITE_REQUIRED_VERSION`.
4. Run all the tests: `ctest --preset all`.
