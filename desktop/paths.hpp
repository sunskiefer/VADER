/* VADER desktop: where the shapes and "User Presets" live, and the example shapes of a first run.
 *   Windows  %APPDATA%\VADER\Shapes        Linux  ~/.local/share/VADER/Shapes   (XDG_DATA_HOME honoured)
 * The folder is named VADER, never the brand with its apostrophe: an apostrophe in a path breaks shell scripts, installers
 * and some hosts' file dialogs. Every path is UTF-8 with / between the folders (the engine splits on '/'; 0.11.1: on Windows
 * desktop/compat.h opens it whatever its letters and length). */
#pragma once
#include <fstream>
#include <string>
#include <vector>
std::string vaderShapesDir();                       /* the Shapes folder (made, with the examples, the first time) */
std::vector<std::string> vaderFolders();            /* the folders added in the window */
bool vaderAddFolder(const std::string &dir);        /* remembers one more; false: it was there already, or can't be written */
std::ifstream vaderOpenIn(const std::string &path);
std::ofstream vaderOpenOut(const std::string &path);
std::string vaderFromAnsi(const std::string &path); /* a path from the framework, which may be in Windows' own code page */
