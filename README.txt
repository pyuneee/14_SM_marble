SMMarble - C programming assignment
Build in the folder containing all source and configuration files.

Windows (VS Code / MSYS2 UCRT64 or MinGW):
  gcc -std=c11 -Wall -Wextra -pedantic main.c smm_object.c smm_database.c -o SMMarble.exe
  ./SMMarble.exe
PowerShell:
  .\SMMarble.exe
Alternatively use make (if installed).
Windows console is set to UTF-8 automatically at startup.
If Korean text still looks wrong, try chcp 65001 in the terminal.

Game: enter player count (1-10), then names.
Enter rolls dice. g shows grades. q quits at the roll prompt.
Type join or drop to choose a lecture.
Enter draws food/festival cards; finish festival mission and press Enter.
30 credits followed by returning home wins.

Config files must be in the current working directory.
The configuration content is unchanged from the original; files use UTF-8 without BOM.
smm_database.c and its header and smm_common.h are unchanged.
Database allocations are reclaimed when the process exits; the supplied
database deletion implementation is not used because its cache/head handling
is unsafe for repeated deletion.
