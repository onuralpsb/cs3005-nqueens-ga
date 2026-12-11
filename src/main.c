/* main.c - entry point: interactive menu or command-line commands. */
#include "ui.h"

int main(int argc, char **argv)
{
    if (argc > 1) return ui_command_line(argc, argv);
    return ui_interactive();
}
