#pragma once

// Commands that need no display, for scripts and agents:
//   kritzel recognize <image> [--json]
// Returns the process exit code, or -1 when the arguments ask for the GUI.
int runCommand(int argc, char *argv[]);
