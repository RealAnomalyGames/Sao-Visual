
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
    g_project.selectedScene = -1;
    g_project.selectedObject = -1;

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
        1100,
        720,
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

            CreateSceneEditor(hwnd);
            CreateObjectEditor(hwnd);

            UpdateLayout(hwnd);
            RefreshWorkspace();
            RefreshSceneEditor();
            RefreshObjectEditor();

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
            int id;
            int notification;

            id = LOWORD(wParam);
            notification = HIWORD(wParam);

            switch (id)
            {
                case ID_FILE_NEW:
                case ID_TOOL_NEW:
                    NewProject(hwnd);
                    RefreshSceneEditor();
                    RefreshObjectEditor();
                    return 0;

                case ID_FILE_OPEN:
                case ID_TOOL_OPEN:
                    if (OpenProject(hwnd))
                    {
                        RefreshSceneEditor();
                        RefreshObjectEditor();
                    }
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
                    RefreshObjectEditor();
                    return 0;

                case ID_ASSET_REMOVE:
                    RemoveSelectedAsset(hwnd);
                    RefreshObjectEditor();
                    return 0;

                case ID_SCENE_NEW:
                case ID_SCENE_NEW_BTN:
                    CreateScene(hwnd);
                    return 0;

                case ID_SCENE_RENAME:
                    RenameScene(hwnd);
                    return 0;

                case ID_SCENE_DELETE:
                case ID_SCENE_DEL_BTN:
                    DeleteScene(hwnd);
                    return 0;

                case ID_SCENE_OPEN:
                    OpenScene(hwnd);
                    return 0;

                case ID_SCENE_BG:
                case ID_SCENE_BG_BTN:
                    AssignSceneBackground(hwnd);
                    return 0;

                case ID_OBJECT_NEW:
                case ID_OBJECT_CREATE:
                    CreateObject(hwnd);
                    return 0;

                case ID_OBJECT_RENAME:
                    RenameObject(hwnd);
                    return 0;

                case ID_OBJECT_DELETE:
                case ID_OBJECT_DELETE:
                    DeleteObject(hwnd);
                    return 0;

                case ID_OBJECT_EDIT:
                case ID_OBJECT_LIST:
                    if (notification == LBN_SELCHANGE)
                        EditObject(hwnd);
                    return 0;

                case ID_OBJECT_APPLY:
                    AssignObjectSprite(hwnd);
                    RenameObject(hwnd);
                    return 0;

                case ID_ASSET_TYPE:
                    if (notification == CBN_SELCHANGE)
                        RefreshWorkspace();
                    return 0;

                case ID_SCENE_LIST:
                    if (notification == LBN_SELCHANGE)
                        OpenScene(hwnd);
                    return 0;

                case ID_HELP_ABOUT:
                    ShowAbout(hwnd);
                    return 0;
            }

            break;
        }

        case WM_CLOSE:
        {
            if (g_project.dirty)
            {
                int result;

                result = MessageBoxA(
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
