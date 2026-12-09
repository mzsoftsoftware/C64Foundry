# C64Foundry Project File Format

**File extension:** `.c64prj`  
**Encoding:** UTF-8  
**Status:** Initial specification

## 1. Purpose

The C64Foundry project file describes the structure of a C64 development project.

It defines:

- The project itself
- Source groups, their language plugins and dialects
- Executable PRG targets
- D64 disk image targets

The format uses a declarative, CMake-inspired function-call syntax.

It is a C64Foundry-specific format and is not interpreted by CMake.

There is no `format_version` declaration.

## 2. General syntax

A project file consists of declarations.

Each declaration has:

- A command name
- An optional object identifier
- An opening parenthesis
- Declaration arguments and lists
- A closing parenthesis

Example:

```cmake
project(HelloWorld
    VERSION 1.0.0
)
```

Whitespace and line breaks separate arguments and are not significant to the meaning of the declaration.

Quoted strings are used for values containing spaces or characters that require quoting, especially file paths.

The parser must report invalid syntax with a meaningful error message and source location.

## 3. Project declaration

Every project file contains exactly one `project()` declaration.

It must be the first declaration in the file.

Syntax:

```cmake
project(ProjectName
    VERSION 1.0.0
)
```

Arguments:

| Argument | Required | Description |
|---|---|---|
| ProjectName | Yes | Name of the project |
| VERSION | Yes | Project version |

The project declaration identifies the project and provides its basic metadata.

## 4. Source groups

`add_source()` defines a named source group.

A source group is a logical element in the project structure. It groups files that share the same language plugin and dialect.

Syntax:

```cmake
add_source(MainSources
    DIALECT BASIC V2
    FILES
        "src/10_init.bas"
        "src/20_variables.bas"
        "src/30_main.bas"
)
```

Arguments:

| Argument | Required | Description |
|---|---|---|
| Name | Yes | Unique source group identifier |
| DIALECT | Yes | Language plugin ID followed by its dialect ID |
| FILES | Yes | One or more source file paths |

### Language plugin and dialect

The `DIALECT` declaration consists of two separate identifiers:

```cmake
DIALECT <PluginId> <DialectId>
```

The first identifier selects the language plugin.

The second identifier selects a dialect provided by that plugin.

Examples:

```cmake
DIALECT BASIC V2
```

```cmake
DIALECT BASIC HARE
```

Both declarations use the `BASIC` language plugin but select different dialects.

A language plugin may provide multiple dialects.

The dialect determines the language-specific behavior, including:

- Syntax highlighting
- Syntax checking
- Language-specific compilation options

The plugin determines how the source files are processed and compiled.

The project format stores the plugin ID and dialect ID. It does not require the plugin to be installed when the project file is opened.

### Source group rules

1. All files in a source group use the same language plugin and dialect.
2. The language plugin and dialect are used by the editor for syntax highlighting and syntax checking.
3. File paths are relative to the project directory.
4. The order of files in `FILES` is significant and must be preserved.
5. A source group creates a logical node in the ProjectExplorer.
6. A source group is not automatically included in an executable.
7. A source group can be referenced by multiple executables.

## 5. Executables

`add_executable()` defines an executable PRG target.

Syntax:

```cmake
add_executable(HelloWorld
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

Rules:

1. `OUTPUT` defines the filename of the generated PRG.
2. `SOURCES` references previously defined source groups.
3. Source group references must appear in the intended processing order.
4. The order of source groups in `SOURCES` is significant and must be preserved.
5. The order of files within each referenced source group is also significant.
6. A source group may be referenced by multiple executables.
7. An executable may reference source groups with different dialects, provided all those dialects are supported by the same language plugin.
8. An executable must not combine source groups that require different language plugins.

The language plugin is determined by the source groups. The Build Engine checks whether all referenced groups can be processed by the same plugin.

The Build Engine determines the actual output location. The project format specifies the output filename.

### Example: Multiple dialects from one plugin

```cmake
add_source(Loader
    DIALECT BASIC V2
    FILES
        "loader/0_load.bas"
        "loader/1_step.bas"
)

add_source(Assembler
    DIALECT BASIC HARE
    FILES
        "assembler/0_xxx.bas"
        "assembler/1_yyy.bas"
)

add_executable(AssemblerProgram
    OUTPUT "Assembler.prg"
    SOURCES
        Loader
        Assembler
)
```

Both source groups use the `BASIC` plugin.

The Build Engine supplies all source files to that plugin in the declared order:

1. `loader/0_load.bas`
2. `loader/1_step.bas`
3. `assembler/0_xxx.bas`
4. `assembler/1_yyy.bas`

The plugin receives the dialect information for each source group and decides how to process the sources.

A plugin may combine all source files into one compilation input or process them individually, depending on its implementation.

## 6. Disk images

`add_disk()` defines a D64 disk image target.

Syntax:

```cmake
add_disk(ProgramDisk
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
2. `EXECUTABLES` references previously defined executable targets.
3. `FILES` contains ordinary files that are added directly to the disk.
4. File paths are relative to the project directory.
5. Executables and ordinary files are maintained as separate lists.
6. No explicit ordering or sorting policy is defined for the resulting disk directory.

At least one entry must be provided in `EXECUTABLES` or `FILES`.

## 7. Declaration order and references

The order of declarations in the project file is significant and must be preserved.

The following rules apply:

1. `project()` must be the first declaration.
2. A source group must be defined before it is referenced by an executable.
3. An executable must be defined before it is referenced by a disk.
4. References to undefined or not-yet-defined objects are errors.
5. The order of entries in `FILES`, `SOURCES` and `EXECUTABLES` must be preserved.

The parser must resolve references while processing the project file in declaration order.

## 8. Comments

Comments start with `#`.

Comments are supported only inside the parentheses of a declaration.

Example:

```cmake
add_source(MainSources
    DIALECT BASIC V2

    # Main application sources
    # Initialization must come first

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

Example output:

```cmake
add_source(MainSources
    # Main application sources
    # Initialization must come first

    DIALECT BASIC V2
    FILES
        "src/10_init.bas"
        "src/20_main.bas"
)
```

The writer does not attempt to restore the original positions of comments.

## 9. Paths and output filenames

All input file paths are relative to the project directory.

The project directory is the directory containing the `.c64prj` file.

Output values specify filenames. The Build Engine is responsible for determining their output locations.

Absolute paths and path variables are not part of the initial format.

## 10. Parser requirements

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

Errors must provide a meaningful message and the corresponding source line. Column information should be included where available.

The parser validates the structure of the `DIALECT` declaration but does not check whether the specified language plugin is installed or supports the requested dialect.

A project is successfully loaded only if the complete file has been parsed and the model has been constructed successfully.

There is no separate ProjectValidator in the initial implementation.

## 11. Project model requirements

The project model must represent all information needed to reconstruct the project:

- Project name and version
- Source groups
- Language plugin IDs
- Dialect IDs
- Ordered source file lists
- Executable definitions
- Output filenames
- Ordered source group references
- Disk definitions
- Ordered executable references
- Ordinary disk file lists
- Declaration order
- Comments belonging to declarations

The model must be able to determine which language plugins are required by the project and by individual executable targets.

The model is the authoritative in-memory representation of the project.

It must not depend on Qt Widgets or on the Language plugin system.

## 12. Writer requirements

The writer serializes the project model into a valid `.c64prj` file.

It must:

- Preserve declaration order.
- Preserve the order of all significant lists.
- Preserve comments and their order within each declaration.
- Emit comments at the beginning of their declaration.
- Write the language plugin ID and dialect ID as separate identifiers in the `DIALECT` declaration.
- Write valid syntax that can be read again by the parser.

The writer does not need to preserve the original whitespace or line breaks.

## 13. Example project

The following example combines all initially supported declarations:

```cmake
project(HelloWorld
    VERSION 1.0.0
)

add_source(MainSources
    # Main application sources
    DIALECT BASIC V2
    FILES
        "src/10_init.bas"
        "src/20_variables.bas"
        "src/30_main.bas"
)

add_source(HareRuntime
    # HARE runtime implementation
    DIALECT BASIC HARE
    FILES
        "runtime/hare.bas"
        "runtime/math.bas"
)

add_executable(HelloWorld
    # Runtime sources are processed after the main sources
    OUTPUT "HelloWorld.prg"
    SOURCES
        MainSources
        HareRuntime
)

add_disk(ProgramDisk
    OUTPUT "ProgramDisk.d64"
    EXECUTABLES
        HelloWorld
    FILES
        "docs/README.txt"
        "data/config.dat"
)
