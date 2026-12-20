# MelvinsQuest Windows double-precision build

Use the game branch for Storm Engineers and its Godot 4.8.0 add-ons.
The two `master` branches mirror Godot and Zylann respectively. The game
branch uses Godot `4.8-stable` (6b1d9928da), the built-in Jolt module and
the exact Voxel Tools revision recorded by the `modules/voxel` gitlink.
The Voxel fork's `mq/export-bindings` branch retains the C# export fix on
top of Zylann's 5c13111d. The fix keeps instance library and graph method
bindings available in the templates as well as the editor.

For repeated headless imports this branch includes Godot's script documentation
shutdown fix (d245eabd1c) and stops Android device polling during export platform
cleanup, before the editor settings disappear.

## Recreate the checkout

```powershell
git clone --branch mq/4.8-stable --recurse-submodules https://github.com/MelvinsQuest/godot.git mq-engine
Set-Location mq-engine
git rev-parse HEAD
git submodule status --recursive
```

Save the full engine commit with each build. To reproduce a previous build,
run `git switch --detach <engine-commit>`, then `git submodule sync --recursive`
and `git submodule update --init --recursive`. A leading space in submodule
status indicates the pinned revision. Avoid `--remote` when reproducing a build.

## Build from clean sources

Use PowerShell 7.4+ on Windows x64. The reference toolchain is Python 3.12.10,
SCons 4.10.1, Visual Studio 2026 with C++ desktop tools (MSVC 14.5),
Windows SDK 10.0.26100.0 and .NET SDK 11.0.101. Install SCons with
`python -m pip install SCons==4.10.1`. For a new machine, install the
Direct3D dependencies with `python misc/scripts/install_d3d12_sdk_windows.py`
from this checkout. The installer replaces its existing SDK directories.

```powershell
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
if (git status --porcelain --ignore-submodules=none) { throw 'Use a clean checkout.' }
if ((git submodule status -- modules/voxel) -notmatch '^ [0-9a-f]{40} ') { throw 'Initialize the pinned voxel submodule.' }

$common = @('platform=windows', 'arch=x86_64', 'precision=double', 'module_mono_enabled=yes',
            'module_voxel_enabled=yes', 'module_jolt_physics_enabled=yes', 'accesskit=no',
            'angle=no', 'd3d12=yes', 'lto=none', '-j20')
scons @common target=editor
$editor = '.\bin\godot.windows.editor.double.x86_64.mono.console.exe'
& $editor --headless --generate-mono-glue modules/mono/glue
python modules/mono/build_scripts/build_assemblies.py --godot-output-dir=bin --godot-platform=windows --precision=double
scons @common target=template_debug
scons @common target=template_release
& $editor --headless --version
```

Adjust the job count to available memory. The version should contain
`4.8.stable.mono.double` and the short engine commit. Keep the editor,
both Windows templates and `bin/GodotSharp` together. Use the generated
`bin/GodotSharp/Tools/nupkgs` packages for C# projects with a dedicated
NuGet cache and source mapping for the Godot packages. Their version
numbers overlap with single-precision packages. See the [Mono build notes](modules/mono/README.md)
for local feed options. Test exported vegetation with the matching templates.

For upstream updates, fetch `godotengine/godot` and `Zylann/godot_voxel`
directly. Publish any required Voxel commit on the MelvinsQuest Voxel
fork before committing the updated gitlink here. Keep the game branch
on its tested engine and SDK line until its consumers are upgraded together.

## Check local planetary navigation

Run `./bin/godot.windows.editor.double.x86_64.mono.console.exe --headless --script misc/scripts/test_mq_planet_navigation.gd`
from the checkout. The check covers the native path query at Earth radius,
blocked cells, diagonal corners, grade, step limits and the Voxel export bindings.

`MQPlanetNavigation.find_path(positions, width, start, goal, center, max_slope_degrees, max_step)`
takes a rectangular, row-major grid of surface contacts in metres in the same
frame as the planet center. Sample the current terrain and mark unavailable or
obstructed positions with `Vector3.INF`. The query returns cell indices from
start through goal, or an empty array when blocked or invalid. Each edge
must meet both the slope and radial height limits. Both orthogonal ways
around a corner must be clear for diagonal motion. The caller owns agent
clearance, invalidation after terrain changes and actual movement. This
local patch represents one surface per cell.
