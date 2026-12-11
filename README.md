# ODCharts

Open-source plugins for OpendTect for creating nice plots.

### Dependencies
| BRANCH | DEPENDENCIES (source code) |
| -------------| ----------------- |
| main | [OpendTect main branch](https://github.com/OpendTect/OpendTect/tree/main), [JKQtPlotter v5.0.0-beta2](https://github.com/jkriege2/JKQtPlotter) (prebuilt static install, set `JKQTPLOTTER_ROOT`) |
| charts8.0 | [OpendTect od8.0 branch](https://github.com/OpendTect/OpendTect/tree/od8.0), [QtCharts 6.8.3](https://dgbearthsciences.sharefile.com/public/share/web-seacb4116ba9c448f856a778aacefd406) | 
| charts7.0 | [Opendtect od7.0 branch](https://github.com/OpendTect/OpendTect/tree/od7.0), [QtCharts 5.15.2](https://dgbearthsciences.sharefile.com/public/share/web-sf9ca427a11964fb9b4bc5a5c2236f4ea) |


## Building with pixi

The `pixi.toml` workspace builds the plugins against an OpendTect checkout that
was itself built with pixi. In that setup Qt and the compiler come from the
OpendTect pixi environment. JKQtPlotter must be installed first; pass its installation folder with `-D JKQTPLOTTER_ROOT=<path>`.

### Prerequisites

- [pixi](https://pixi.sh) installed (`pixi --version`).
- An OpendTect source checkout of the matching branch, built once with its own
  pixi environment. The workspace expects:
  - `$OpendTect_DIR/.pixi/envs/default` (Qt and toolchain),
  - `$OpendTect_DIR/inst` (installed OpendTect libraries and CMake modules).
- The ODCharts branch matching that OpendTect branch.

`pixi run` installs the workspace environment from `pixi.lock` on first use.

### Configure the paths

The values in `[activation.env]` in `pixi.toml` are machine specific. Edit them
before the first build:

| Variable | Meaning |
| --- | --- |
| `OpendTect_DIR` | Root of the OpendTect source checkout |
| `OD_BINARY_BASEDIR` | OpendTect install tree; the plugins are installed below `$OD_BINARY_BASEDIR/bin/lux64` |
| `OD_PIXI_PREFIX` | OpendTect pixi environment, normally `$OpendTect_DIR/.pixi/envs/default` |

Values in `[activation.env]` take precedence over exported shell variables, so
exporting `OpendTect_DIR` in your shell will not override the file. Edit
`pixi.toml` (or define a task-level `env`) instead. After changing a path, run
`pixi run reconfigure` so CMake picks it up.

### Tasks

| Task | Description |
| --- | --- |
| `pixi run config` | Configure `build_pixi` (run once, or after `clean`) |
| `pixi run build` | Build and install the Release configuration |
| `pixi run build-dev` | Build and install the Debug configuration |
| `pixi run reconfigure` | `clean` followed by `config` |
| `pixi run clean` | Remove `build_pixi` |
| `pixi run release` | Run the installed `od_main` |
| `pixi run logviewer` | Run the installed `od_LogViewer` |
| `pixi run debug` | Start `gdb` on the installed Debug `od_main` |

Typical first build:

```bash
pixi run config
pixi run build
pixi run logviewer
```

`build` and `build-dev` call `cmake --install`, so the plugin libraries and
executables are copied into `$OD_BINARY_BASEDIR/bin/lux64/{Release,Debug}` and
are immediately available to that OpendTect installation. The local build tree
is `build_pixi/`; both it and `.pixi/` are ignored by git.

### Headless runs

The `release`, `logviewer` and `debug` tasks set `QT_QPA_PLATFORM=xcb`. For a
headless run (tests, CI), bypass the task and select the offscreen plugin
explicitly. It is part of the OpendTect pixi environment, not the installed
OpendTect tree (`libqoffscreen.so` under
`$OD_PIXI_PREFIX/lib/qt6/plugins/platforms`):

```bash
pixi run -- 'env QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORM_PLUGIN_PATH=$OD_PIXI_PREFIX/lib/qt6/plugins/platforms $OD_BINARY_BASEDIR/bin/lux64/Release/od_LogViewer'
```

Use `QT_QPA_PLATFORM_PLUGIN_PATH`, not `QT_PLUGIN_PATH`: OpendTect unsets the
latter on startup.

### Windows

The workspace declares `win-64` dependencies (VS2022) and a Windows `release`
task. The `logviewer` task is Linux-only, and the Windows `debug` task assumes
`gdb` is installed. The `config` task currently passes GNU-style linker flags;
adapt those for MSVC before using the workspace on Windows.


