
#include <windows.h>

#define ID_FILE_NEW     1001
#define ID_FILE_OPEN    1002
#define ID_FILE_EXIT    1003
#define ID_HELP_ABOUT   1004

#define ID_TOOL_NEW     1101
#define ID_TOOL_OPEN    1102
#define ID_TOOL_SAVE    1103

#define ID_WORKSPACE    2001
#define ID_STATUS       2002

static HWND g_workspace = NULL;
static HWND g_status = NULL;

static void UpdateLayout(HWND hwnd)
{
    RECT rc;
    GetClientRect(hwnd, &rc);

    int width = rc.right;
    int height = rc.bottom;

    int statusHeight = 22;
    int toolbarHeight = 42;

    MoveWindow(g_workspace,
        8, toolbarHeight + 8,
        width - 16,
        height - toolbarHeight - statusHeight - 24,
        TRUE);

    MoveWindow(g_status,
        0, height - statusHeight,
        width, statusHeight,
        TRUE);
}

static void CreateApplicationMenu(HWND hwnd)
{
    HMENU menu = CreateMenu();

    HMENU fileMenu = CreatePopupMenu();
    HMENU editMenu = CreatePopupMenu();
    HMENU viewMenu = CreatePopupMenu();
    HMENU helpMenu = CreatePopupMenu();

    AppendMenuA(fileMenu, MF_STRING, ID_FILE_NEW, "&New Project");
    AppendMenuA(fileMenu, MF_STRING, ID_FILE_OPEN, "&Open Project...");
    AppendMenuA(fileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(fileMenu, MF_STRING, ID_FILE_EXIT, "E&xit");

    AppendMenuA(editMenu, MF_STRING | MF_GRAYED, 0, "&Edit");
    AppendMenuA(viewMenu, MF_STRING | MF_GRAYED, 0, "&View");

    AppendMenuA(helpMenu, MF_STRING, ID_HELP_ABOUT, "&About Sao Visual");

    AppendMenuA(menu, MF_POPUP, (UINT_PTR)fileMenu, "&File");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)editMenu, "&Edit");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)viewMenu, "&View");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)helpMenu, "&Help");

    SetMenu(hwnd, menu);
}

static void CreateToolbar(HWND hwnd)
{
    CreateWindowExA(
        0, "BUTTON", "New",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        8, 6, 75, 28,
        hwnd, (HMENU)ID_TOOL_NEW,
        GetModuleHandle(NULL), NULL);

    CreateWindowExA(
        0, "BUTTON", "Open",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        89, 6, 75, 28,
        hwnd, (HMENU)ID_TOOL_OPEN,
        GetModuleHandle(NULL), NULL);

    CreateWindowExA(
        0, "BUTTON", "Save",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        170, 6, 75, 28,
        hwnd, (HMENU)ID_TOOL_SAVE,
        GetModuleHandle(NULL), NULL);
}

static void CreateWorkspace(HWND hwnd)
{
    g_workspace = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "STATIC",
        "Welcome to Sao Visual\r\n\r\n"
        "Your game development workspace will appear here.\r\n\r\n"
        "Create or open a project to get started.",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        8, 50, 600, 400,
        hwnd, (HMENU)ID_WORKSPACE,
        GetModuleHandle(NULL), NULL);

    g_status = CreateWindowExA(
        0,
        "STATIC",
        "Ready",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        0, 0, 0, 0,
        hwnd, (HMENU)ID_STATUS,
        GetModuleHandle(NULL), NULL);
}

static LRESULT CALLBACK WindowProcedure(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (message)
    {
        case WM_CREATE:
            CreateApplicationMenu(hwnd);
            CreateToolbar(hwnd);
            CreateWorkspace(hwnd);
            return 0;

        case WM_SIZE:
            UpdateLayout(hwnd);
            return 0;

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case ID_FILE_NEW:
                case ID_TOOL_NEW:
                    MessageBoxA(hwnd,
                        "Project creation will be implemented in M2.",
                        "Sao Visual",
                        MB_OK | MB_ICONINFORMATION);
                    return 0;

                case ID_FILE_OPEN:
                case ID_TOOL_OPEN:
                    MessageBoxA(hwnd,
                        "Project opening will be implemented in M2.",
                        "Sao Visual",
                        MB_OK | MB_ICONINFORMATION);
                    return 0;

                case ID_TOOL_SAVE:
                    MessageBoxA(hwnd,
                        "Project saving will be implemented in M2.",
                        "Sao Visual",
                        MB_OK | MB_ICONINFORMATION);
                    return 0;

                case ID_FILE_EXIT:
                    DestroyWindow(hwnd);
                    return 0;

                case ID_HELP_ABOUT:
                    MessageBoxA(hwnd,
                        "Sao Visual\r\n"
                        "Visual 2D Game Development Framework\r\n\r\n"
                        "M1 - Application Foundation\r\n"
                        "32-bit Windows Application",
                        "About Sao Visual",
                        MB_OK | MB_ICONINFORMATION);
                    return 0;
            }
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcA(hwnd, message, wParam, lParam);
}

int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE previousInstance,
    LPSTR commandLine,
    int showCommand)
{
    WNDCLASSA wc;

    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProcedure;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = instance;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "SaoVisualMainWindow";

    if (!RegisterClassA(&wc))
        return 1;

    HWND hwnd = CreateWindowExA(
        0,
        "SaoVisualMainWindow",
        "Sao Visual",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        900,
        650,
        NULL,
        NULL,
        instance,
        NULL);

    if (!hwnd)
        return 1;

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG msg;

    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return (int)msg.wParam;
}
