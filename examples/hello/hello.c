// SPDX-License-Identifier: GPL-3.0-or-later
// Hello, the application that the example kit installs: a window that says
// where it comes from, closed by a click or a key.
#include <Dialogs.h>
#include <Events.h>
#include <Fonts.h>
#include <Menus.h>
#include <TextEdit.h>
#include <Windows.h>

static void draw(WindowPtr window)
{
    SetPort(window);
    EraseRect(&window->portRect);
    MoveTo(20, 30);
    DrawString("\pHello 1.0, installed by Apple's Installer.");
    MoveTo(20, 55);
    DrawString("\pClick or press a key to quit.");
}

int main(void)
{
    InitGraf(&qd.thePort);
    InitFonts();
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(NULL);
    InitCursor();
    FlushEvents(everyEvent, 0);

    Rect bounds;
    SetRect(&bounds, 60, 80, 420, 160);
    WindowPtr window = NewWindow(NULL, &bounds, "\pHello", true, documentProc, (WindowPtr)-1, false, 0);
    for (;;) {
        EventRecord event;
        SystemTask();
        if (!GetNextEvent(everyEvent, &event))
            continue;
        if (event.what == updateEvt) {
            BeginUpdate(window);
            draw(window);
            EndUpdate(window);
        } else if (event.what == mouseDown || event.what == keyDown) {
            break;
        }
    }
    return 0;
}
