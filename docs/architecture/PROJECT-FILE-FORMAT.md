# C64Foundry Project File Format

**File extension:** `.c64prj`  
**Encoding:** UTF-8  
**Status:** Initial specification

## 1. Purpose

The C64Foundry project file describes the structure of a C64 development project.

It defines:

- The project itself
- Source groups and their dialects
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

A source group is a logical element in the project structure. It groups files that share the same dialect.

Syntax:

```cmake
add_source(MainSources
    DIALECT BASIC_V2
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
| DIALECT | Yes | Dialect used by all files in this group |
| FILES | Yes | One or more source file paths |

Initially supported dialects:

- `BASIC_V2`
- `HARE_BASIC`

Rules:

1. All files in a source group use the same dialect.
2. The dialect is also used by the editor for syntax highlighting and syntax checking.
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

The build system determines the actual output location. The project format specifies the output filename.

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
    DIALECT BASIC_V2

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

    DIALECT BASIC_V2
    FILES
        "src/10_init.bas"
        "src/20_main.bas"
)
```

The writer does not attempt to restore the original positions of comments.

## 9. Paths and output filenames

All input file paths are relative to the project directory.

The project directory is the directory containing the `.c64prj` file.

Output values specify filenames. The build system is responsible for determining their output locations.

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
- Invalid dialect values
- Duplicate object definitions
- References to undefined objects
- References to objects defined later in the file
- Invalid list entries

Errors must provide a meaningful message and the corresponding source line. Column information should be included where available.

A project is successfully loaded only if the complete file has been parsed and the model has been constructed successfully.

There is no separate ProjectValidator in the initial implementation.

## 11. Project model requirements

The project model must represent all information needed to reconstruct the project:

- Project name and version
- Source groups
- Source dialects
- Ordered source file lists
- Executable definitions
- Output filenames
- Ordered source group references
- Disk definitions
- Ordered executable references
- Ordinary disk file lists
- Declaration order
- Comments belonging to declarations

The model is the authoritative in-memory representation of the project.

It must not depend on Qt Widgets.

## 12. Writer requirements

The writer serializes the project model into a valid `.c64prj` file.

It must:

- Preserve declaration order.
- Preserve the order of all significant lists.
- Preserve comments and their order within each declaration.
- Emit comments at the beginning of their declaration.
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
    DIALECT BASIC_V2
    FILES
        "src/10_init.bas"
        "src/20_variables.bas"
        "src/30_main.bas"
)

add_source(HareRuntime
    # HARE runtime implementation
    DIALECT HARE_BASIC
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
```

