
#include "app.h"
#include <string.h>

HINSTANCE g_instance = NULL;
HWND g_mainWindow = NULL;

HWND g_projectInfo = NULL;
HWND g_assetType = NULL;
HWND g_assetList = NULL;
HWND g_status = NULL;

ProjectData g_project;

LRESULT CALLBACK WindowProcedure(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
);

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpCmdLine,
    int nCmdShow
)
{
    WNDCLASSA wc;
    HWND hwnd;
    MSG msg;

    (void)hPrevInstance;
    (void)lpCmdLine;

    g_instance = hInstance;

    memset(&g_project, 0, sizeof(g_project));

    g_project.width = 20;
    g_project.height = 16;
    g_project.gridSize = 20;
    g_project.stepsPerSecond = 10;
    g_project.loaded = FALSE;
    g_project.dirty = FALSE;

    memset(&wc, 0, sizeof(wc));

    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProcedure;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = APP_CLASS;

    if (!RegisterClassA(&wc))
    {
        MessageBoxA(
            NULL,
            "Unable to register the application window.",
            APP_TITLE,
            MB_OK | MB_ICONERROR
        );

        return 1;
    }

    hwnd = CreateWindowExA(
        0,
        APP_CLASS,
        APP_TITLE,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        950,
        650,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (!hwnd)
    {
        MessageBoxA(
            NULL,
            "Unable to create the application window.",
            APP_TITLE,
            MB_OK | MB_ICONERROR
        );

        return 1;
    }

    g_mainWindow = hwnd;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        if (!IsDialogMessageA(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    return (int)msg.wParam;
}

LRESULT CALLBACK WindowProcedure(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
)
{
    switch (message)
    {
        case WM_CREATE:
        {
            CreateApplicationMenu(hwnd);
            CreateToolbar(hwnd);
            CreateWorkspace(hwnd);
            UpdateLayout(hwnd);

            SetStatus("Ready - No project loaded");

            return 0;
        }

        case WM_SIZE:
        {
            UpdateLayout(hwnd);
            return 0;
        }

        case WM_COMMAND:
        {
            switch (LOWORD(wParam))
            {
                case ID_FILE_NEW:
                case ID_TOOL_NEW:
                    NewProject(hwnd);
                    return 0;

                case ID_FILE_OPEN:
                case ID_TOOL_OPEN:
                    OpenProject(hwnd);
                    return 0;

                case ID_FILE_SAVE:
                case ID_TOOL_SAVE:
                    SaveProject(hwnd, FALSE);
                    return 0;

                case ID_FILE_SAVEAS:
                    SaveProject(hwnd, TRUE);
                    return 0;

                case ID_FILE_EXIT:
                    SendMessageA(hwnd, WM_CLOSE, 0, 0);
                    return 0;

                case ID_PROJECT_PROP:
                    ShowProjectProperties(hwnd);
                    return 0;

                case ID_ASSET_IMPORT:
                case ID_TOOL_IMPORT:
                    ImportAsset(hwnd);
                    return 0;

                case ID_ASSET_REMOVE:
                    RemoveSelectedAsset(hwnd);
                    return 0;

                case ID_HELP_ABOUT:
                    ShowAbout(hwnd);
                    return 0;

                case ID_ASSET_TYPE:
                    RefreshWorkspace();
                    return 0;
            }

            break;
        }

        case WM_CLOSE:
        {
            if (g_project.dirty)
            {
                int result = MessageBoxA(
                    hwnd,
                    "This project has unsaved changes.\n\n"
                    "Do you want to save before exiting?",
                    APP_TITLE,
                    MB_YESNOCANCEL | MB_ICONWARNING
                );

                if (result == IDCANCEL)
                    return 0;

                if (result == IDYES)
                {
                    if (!SaveProject(hwnd, FALSE))
                        return 0;
                }
            }

            DestroyWindow(hwnd);
            return 0;
        }

        case WM_DESTROY:
        {
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProcA(hwnd, message, wParam, lParam);
}
