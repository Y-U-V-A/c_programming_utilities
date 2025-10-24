Usage: compiledb [OPTIONS] COMMAND [ARGS]...

  Clang's Compilation Database generator for make-based build systems. When no
  subcommand is used it will parse build log/commands and generates its
  corresponding Compilation database.

Options:
  -p, --parse FILENAME   Build log file to parse compilation commands
                         from.(Default: stdin)
  -o, --output FILENAME  Output file path (Default: compile_commands.json). If
                         -f/--overwrite is not specified, this file is updated
                         with the new contents. Use '-' to output to stdout
  -d, --build-dir PATH   Path to be used as initial build dir
  -e, --exclude TEXT     Regular expressions to exclude files.
  -n, --no-build         Only generates compilation db file.
  -v, --verbose          Print verbose messages.
  -f, --overwrite        Overwrite compile_commands.json instead of just
                         updating it.
  -S, --no-strict        Do not check if source files exist in the file
                         system.
  -m, --macros           Add predefined compiler macros to the compilation
                         database. Make sure that all of the used compilers
                         are in your $PATH
  --full-path            Write full path to the compiler executable.
  --command-style        Output compilation database with single "command"
                         string rather than the default "arguments" list of
                         strings.
  -h, --help             Show this message and exit.

Commands:
  make  Generates compilation database file for an arbitrary GNU Make...
