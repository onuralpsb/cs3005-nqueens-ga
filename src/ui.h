/* ui.h - console interaction (menu and command-line front end). */
#ifndef NQ_UI_H
#define NQ_UI_H

int ui_interactive(void);
/* Non-interactive commands; returns the process exit code. */
int ui_command_line(int argc, char **argv);

#endif
