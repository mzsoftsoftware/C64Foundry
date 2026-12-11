
# C64Foundry Project File Format

**File extension:** `.c64prj`  
**Encoding:** UTF-8  
**Status:** Current specification

## 1. Purpose

The C64Foundry project file describes the structure and execution configuration of a C64 development project.

It defines:

- The project itself
- Source groups, their language plugins and dialects
- Executable PRG targets
- D64 disk image targets
- Named Run configurations

The format uses a declarative, CMake-inspired function-call syntax.

It is a C64Foundry-specific format and is not interpreted by CMake.

There is no `format_version` declaration.

## 2. General syntax

A project file consists of declarations.

Each declaration has a command name, an opening parenthesis, declaration arguments and lists, and a closing parenthesis.

The supported declaration names are:

- `project()`
- `source()`
- `executable()`
- `disk()`
- `run()`

Declaration names do not use an `add_` prefix.

Whitespace and line breaks separate arguments and are not significant to the meaning of the declaration.

Quoted strings are used for values containing spaces or characters that require quoting, especially file paths.

The parser must report invalid syntax with a meaningful error message and source location.

## 3. Project declaration

Every project file contains exactly one `project()` declaration.

It must be the first declaration in the file.

Syntax:

```cmake
project(BasASM64
    VERSION 1.0
    SOURCE_DIR Sources
    BUILD_DIR Build
    DEFAULT_RUN NormalStart
)
```

Arguments:

| Argument | Required | Default | Description |
|---|---|---|---|
| ProjectName | Yes | — | Name of the project |
| VERSION | Yes | — | Project version |
| SOURCE_DIR | No | `.` | Root directory for source groups |
| BUILD_DIR | No | `Build` | Directory for all build results |
| DEFAULT_RUN | No | — | Run configuration used by the project-level Run command |

`SOURCE_DIR` and `BUILD_DIR` are relative to the directory containing the `.c64prj` file.

`DEFAULT_RUN` must reference a Run configuration defined in the project.

The parser validates `DEFAULT_RUN` after processing all declarations. This allows the project declaration to remain at the beginning of the file.

Only one `project()` declaration is permitted.

## 4. Source groups

`source()` defines a named source group.

A source group is a logical element in the project structure. It groups files that share the same language plugin and dialect.

Syntax:

```cmake
source(MainSources
    DIALECT BASIC V2
    DIR Main
    FILES
        "10_init.bas"
        "20_variables.bas"
        "30_main.bas"
)
```

Arguments:

| Argument | Required | Description |
|---|---|---|
| Name | Yes | Unique source group identifier |
| DIALECT | Yes | Language plugin ID followed by its dialect ID |
| DIR | No | Subdirectory below `SOURCE_DIR` |
| FILES | Yes | One or more source file paths |

### Language plugin and dialect

The `DIALECT` declaration consists of two separate identifiers:

```cmake
DIALECT <PluginId> <DialectId>
```

The first identifier selects the language plugin.

The second identifier selects a dialect provided by that plugin.

The current BASIC plugin uses these identifiers:

| Plugin ID | Dialect ID | Description |
|---|---|---|
| `BASIC` | `V2` | Commodore BASIC V2 |
| `BASIC` | `HARE` | HARE-BASIC |

A language plugin may provide multiple dialects.

The dialect determines language-specific behavior, including syntax highlighting and language-specific compilation options.

The plugin determines how the source files are processed and compiled.

The project format stores the plugin ID and dialect ID. It does not require the plugin to be installed when the project file is opened.

### Source paths

`SOURCE_DIR` defines the global source root relative to the project directory.

`DIR` optionally defines a subdirectory below that root.

If `DIR` is omitted, the source group uses `SOURCE_DIR` directly.

Every entry in `FILES` is relative to the resulting source-group directory.

For example:

```cmake
project(Example
    VERSION 1.0
    SOURCE_DIR Src
)

source(Main
    DIALECT BASIC V2
    DIR Basic
    FILES
        "Loader.bas"
        "Main.bas"
)
```

The file `Loader.bas` is resolved relative to:

```text
<ProjectDirectory>/Src/Basic
```

### Source group rules

1. All files in a source group use the same language plugin and dialect.
2. File paths are relative to the source-group directory.
3. The order of files in `FILES` is significant and must be preserved.
4. A source group creates a logical node in the ProjectExplorer.
5. A source group is not automatically included in an executable.
6. A source group can be referenced by multiple executables.

## 5. Executables

`executable()` defines an executable PRG target.

Syntax:

```cmake
executable(HelloWorld
    OUTPUT "HelloWorld.prg"
    SOURCES
        MainSources
        HareRuntime
)
```

Arguments:

| Argument | Required | Description |
|---|---|---|
| Name | Yes | Unique executable identifier |
| OUTPUT | Yes | Output filename |
| SOURCES | Yes | Ordered list of source group references |
| REMOVE_REM | No | Removes BASIC REM comments during processing |
| REPLACEMENTS | No | Path to an ordered replacement table |

Rules:

1. `OUTPUT` defines the filename of the generated PRG.
2. The output file is written below `BUILD_DIR`.
3. `SOURCES` references previously defined source groups.
4. Source group references must appear in the intended processing order.
5. The order of source groups in `SOURCES` is significant and must be preserved.
6. The order of files within each referenced source group is also significant.
7. A source group may be referenced by multiple executables.
8. An executable may reference multiple dialects provided all those dialects are supported by the same language plugin.
9. An executable must not combine source groups that require different language plugins.

The language plugin is determined by the source groups.

The language plugin owns the complete language-specific build process, including source resolution, processing, syntax checking and compilation.

`REMOVE_REM` and `REPLACEMENTS` are optional language-specific processing options. Their interpretation belongs to the language plugin.

## 6. Disk images

`disk()` defines a D64 disk image target.

Syntax:

```cmake
disk(ProgramDisk
    OUTPUT "ProgramDisk.d64"
    EXECUTABLES
        HelloWorld
    FILES
        "docs/README.txt"
        "data/config.dat"
)
```

Arguments:

| Argument | Required | Description |
|---|---|---|
| Name | Yes | Unique disk identifier |
| OUTPUT | Yes | Output disk image filename |
| EXECUTABLES | No | References to executable targets |
| FILES | No | Ordinary file paths |

Rules:

1. `OUTPUT` defines the disk image filename.
2. The output image is written below `BUILD_DIR`.
3. `EXECUTABLES` references previously defined executable targets.
4. `FILES` contains ordinary files that are added directly to the disk.
5. Ordinary file paths are relative to the project directory.
6. Executables and ordinary files are maintained as separate lists.
7. No explicit ordering or sorting policy is defined for the resulting disk directory.

At least one entry must be provided in `EXECUTABLES` or `FILES`.

## 7. Run configurations

`run()` defines a named Run configuration.

A project may contain multiple Run configurations.

A Run configuration describes an ordered sequence of operations to perform with the C64 emulator.

Syntax:

```cmake
run(NormalStart
    LOAD_PRG "BasASM64.prg"
)
```

Arguments:

| Argument | Required | Description |
|---|---|---|
| Name | Yes | Unique Run configuration identifier |
| LOAD_PRG | At least one | PRG file to load into the C64 |

The initial implementation supports `LOAD_PRG`.

A Run configuration may contain multiple `LOAD_PRG` operations. Their order is significant and must be preserved.

### LOAD_PRG

`LOAD_PRG` references a PRG file directly.

It does not reference an executable declaration.

The filename is resolved relative to `BUILD_DIR`.

For example:

```cmake
project(Example
    VERSION 1.0
    BUILD_DIR Build
)

run(NormalStart
    LOAD_PRG "Loader.prg"
    LOAD_PRG "Program.prg"
)
```

The files are resolved relative to:

```text
<ProjectDirectory>/Build
```

A Run configuration is independent of executable declarations. It may load any PRG file present in the build directory.

### Run execution rules

1. Run configurations are displayed as nodes in the ProjectExplorer.
2. A Run node can be executed directly through its context menu.
3. The project-level Run command executes the configuration named by `DEFAULT_RUN`.
4. If `DEFAULT_RUN` is not specified, the project-level Run command is unavailable.
5. A Run configuration does not automatically trigger a Build.
6. All files referenced by the selected Run configuration must be checked before execution begins.
7. If a referenced file is missing or invalid, the Run must be aborted before changing the emulator state.
8. Run operations are executed in their declared order.

The initial execution sequence starts the C64, loads the referenced PRG files and then resumes emulation.

The Run implementation must respect the emulator's requirement that program loading takes place while the C64 is paused.

The Run model allows additional operation types in the future. Examples include waiting for emulator signals, inspecting printer output and performing disk operations. These operations are not part of the initial implementation.

## 8. Declaration order and references

The order of declarations in the project file is significant and must be preserved.

The following rules apply:

1. `project()` must be the first declaration.
2. A source group must be defined before it is referenced by an executable.
3. An executable must be defined before it is referenced by a disk.
4. Run configurations reference files directly and do not require executable declarations.
5. `DEFAULT_RUN` must reference a Run configuration defined in the project.
6. References to undefined or not-yet-defined source groups and executables are errors.
7. The order of entries in `FILES`, `SOURCES`, `EXECUTABLES` and Run operations must be preserved.

The parser resolves source and executable references while processing declarations in order.

The `DEFAULT_RUN` reference is validated after all declarations have been processed.

## 9. Comments

Comments start with `#`.

Comments are supported only inside the parentheses of a declaration.

Example:

```cmake
source(MainSources
    # Main application sources
    # Initialization must come first

    DIALECT BASIC V2
    FILES
        "src/10_init.bas"
        "src/20_main.bas"
)
```

Rules:

1. Comments belong to the declaration in which they appear.
2. Comments are additional data in the project model.
3. Comments are not displayed as nodes in the ProjectExplorer.
4. Comment text and the order of comments within a declaration must be preserved.
5. The original position of a comment within a declaration does not need to be preserved.
6. Comments outside declarations are not supported.

### Writer behavior

The writer always emits all comments belonging to a declaration immediately after its opening declaration line.

Comments are emitted before the other declaration arguments and lists.

The writer does not attempt to restore the original positions of comments.

## 10. Paths and directories

The directory containing the `.c64prj` file is the project directory.

All configured directories are relative to this project directory.

| Path | Base directory |
|---|---|
| `SOURCE_DIR` | Project directory |
| Source `DIR` | `SOURCE_DIR` |
| Source `FILES` | Source-group directory |
| `BUILD_DIR` | Project directory |
| Executable `OUTPUT` | `BUILD_DIR` |
| Disk `OUTPUT` | `BUILD_DIR` |
| Disk `FILES` | Project directory |
| Run `LOAD_PRG` | `BUILD_DIR` |

`BUILD_DIR` is the common destination for all build results.

There is no separate `OUTPUT_DIR` in the initial format.

A future output directory may be introduced if Run operations need to produce files such as printer output or other runtime artifacts. Such a directory is not part of the current specification.

Absolute paths and path variables are not part of the initial format.

## 11. Parser requirements

The parser reads the complete project file and constructs the in-memory project model.

It is responsible for syntactic and structural checks.

At minimum, it must detect:

- Invalid syntax
- Unbalanced parentheses
- Unknown declarations
- Unknown keywords
- Missing required arguments
- Missing or empty required lists
- Missing language plugin or dialect identifiers
- Duplicate object definitions
- References to undefined objects
- References to objects defined later in the file
- Invalid list entries
- Unsupported Run operations
- Missing or invalid `DEFAULT_RUN` references

Errors must provide a meaningful message and the corresponding source line. Column information should be included where available.

The parser validates the structure of the `DIALECT` declaration but does not check whether the specified language plugin is installed or supports the requested dialect.

A project is successfully loaded only if the complete file has been parsed and the model has been constructed successfully.

There is no separate ProjectValidator.

## 12. Project model requirements

The project model must represent all information needed to reconstruct the project:

- Project name and version
- Source and build directories
- Optional default Run configuration
- Source groups
- Language plugin IDs
- Dialect IDs
- Optional source-group directories
- Ordered source file lists
- Executable definitions
- Output filenames
- Ordered source group references
- Executable processing options
- Disk definitions
- Ordered executable references
- Ordinary disk file lists
- Named Run configurations
- Ordered Run operations and their arguments
- Declaration order
- Comments belonging to declarations

The model is independent of Qt Widgets and the Language plugin system.

The model does not execute builds or Run operations.

## 13. Writer requirements

The writer serializes the project model into a valid `.c64prj` file.

It must:

- Preserve declaration order.
- Preserve the order of all significant lists.
- Preserve comments and their order within each declaration.
- Emit comments at the beginning of their declaration.
- Write the language plugin ID and dialect ID as separate identifiers in the `DIALECT` declaration.
- Write valid syntax that can be read again by the parser.
- Write the optional `DEFAULT_RUN` property when configured.
- Write Run operations in their original order.

The writer does not need to preserve the original whitespace or line breaks.

## 14. Complete example project

```cmake
project(BasASM64
    VERSION 1.0
    SOURCE_DIR Sources
    BUILD_DIR Build
    DEFAULT_RUN NormalStart
)

source(Loader
    DIALECT BASIC V2
    FILES
        "00_Loader.bas"
        "00_Tools.bas"
)

source(Main
    DIALECT BASIC HARE
    DIR Main
    FILES
        "00_Main.bas"
        "10_Game.bas"
)

executable(BasASM64
    OUTPUT "BasASM64.prg"
    SOURCES
        Loader
)

disk(ProgramDisk
    OUTPUT "ProgramDisk.d64"
    EXECUTABLES
        BasASM64
)

run(NormalStart
    LOAD_PRG "BasASM64.prg"
)
```

