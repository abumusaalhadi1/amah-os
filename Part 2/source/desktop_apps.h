#ifndef DESKTOP_APPS_H
#define DESKTOP_APPS_H

#define APP_TERMINAL 2
#define APP_CALCULATOR 3
#define APP_MEMORY 4

void apps_draw(int id, int x, int y);
void apps_key(int id, char key);
void apps_click(int id, int x, int y);
void apps_close(int id);

#endif
