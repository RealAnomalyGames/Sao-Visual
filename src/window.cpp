
#include "app.h"
#include <stdio.h>
#include <string.h>

void CreateToolbar(HWND hwnd)
{
    CreateWindowExA(
        0, "BUTTON", "New",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 70, 28,
        hwnd, (HMENU)ID_TOOL_NEW, g_instance, NULL
    );

    CreateWindowExA(
        0, "BUTTON", "Open",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 70, 28,
        hwnd, (HMENU)ID_TOOL_OPEN, g_instance, NULL
    );

    CreateWindowExA(
        0, "BUTTON", "Save",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 70, 28,
        hwnd, (HMENU)ID_TOOL_SAVE, g_instance, NULL
    );

    CreateWindowExA(
        0, "BUTTON", "Import Asset",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 105, 28,
        hwnd, (HMENU)ID_TOOL_IMPORT, g_instance, NULL
    );
}

void CreateWorkspace(HWND hwnd)
{
    g_projectInfo = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "STATIC",
        "No project loaded",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        0, 0, 250, 100,
        hwnd,
        (HMENU)ID_PROJECT_INFO,
        g_instance,
        NULL
    );

    g_assetType = CreateWindowExA(
        0,
        "COMBOBOX",
        "",
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
        0, 0, 220, 200,
        hwnd,
        (HMENU)ID_ASSET_TYPE,
        g_instance,
        NULL
    );

    SendMessageA(g_assetType, CB_ADDSTRING, 0, (LPARAM)"All Assets");
    SendMessageA(g_assetType, CB_ADDSTRING, 0, (LPARAM)"Sprites");
    SendMessageA(g_assetType, CB_ADDSTRING, 0, (LPARAM)"Backgrounds");
    SendMessageA(g_assetType, CB_ADDSTRING, 0, (LPARAM)"Sounds");
    SendMessageA(g_assetType, CB_ADDSTRING, 0, (LPARAM)"Objects");

    SendMessageA(g_assetType, CB_SETCURSEL, 0, 0);

    g_assetList = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "LISTBOX",
        "",
        WS_CHILD | WS_VISIBLE | LBS_NOTIFY | LBS_STANDARD | WS_VSCROLL,
        0, 0, 220, 300,
        hwnd,
        (HMENU)ID_ASSET_LIST,
        g_instance,
        NULL
    );

    g_status = CreateWindowExA(
        0,
        "STATIC",
        "Ready",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        0, 0, 500, 22,
        hwnd,
        (HMENU)ID_STATUS,
        g_instance,
        NULL
    );
}

void UpdateLayout(HWND hwnd)
{
    RECT rc;
    int width;
    int height;
    int panelWidth;
    HWND child;
    int x;

    GetClientRect(hwnd, &rc);

    width = rc.right - rc.left;
    height = rc.bottom - rc.top;

    panelWidth = 250;

    if (width < 650)
        panelWidth = 180;

    if (panelWidth > width - 100)
        panelWidth = width - 100;

    if (panelWidth < 150)
        panelWidth = 150;

    /* Toolbar */
    x = 8;
    child = GetWindow(hwnd, GW_CHILD);

    while (child)
    {
        int id;
        int buttonWidth;

        id = GetDlgCtrlID(child);
        buttonWidth = 70;

        if (id == ID_TOOL_IMPORT)
            buttonWidth = 105;

        if (id == ID_TOOL_NEW ||
            id == ID_TOOL_OPEN ||
            id == ID_TOOL_SAVE ||
            id == ID_TOOL_IMPORT)
        {
            MoveWindow(
                child,
                x,
                8,
                buttonWidth,
                28,
                TRUE
            );

            x += buttonWidth + 5;
        }

        child = GetWindow(child, GW_HWNDNEXT);
    }

    /* Project information */
    if (g_projectInfo)
    {
        MoveWindow(
            g_projectInfo,
            8,
            45,
            panelWidth - 16,
            145,
            TRUE
        );
    }

    /* Asset filter */
    if (g_assetType)
    {
        MoveWindow(
            g_assetType,
            8,
            200,
            panelWidth - 16,
            200,
            TRUE
        );
    }

    /* Asset list */
    if (g_assetList)
    {
        MoveWindow(
            g_assetList,
            8,
            230,
            panelWidth - 16,
            height - 270,
            TRUE
        );
    }

    /* Status bar */
    if (g_status)
    {
        MoveWindow(
            g_status,
            8,
            height - 25,
            width - 16,
            20,
            TRUE
        );
    }
}

void SetStatus(const char *message)
{
    if (g_status)
        SetWindowTextA(g_status, message);
}

void RefreshWorkspace(void)
{
    char info[1024];
    char line[256];
    int i;
    int selectedType;

    if (!g_projectInfo || !g_assetList || !g_assetType)
        return;

    if (!g_project.loaded)
    {
        SetWindowTextA(
            g_projectInfo,
            "No project loaded.\r\n\r\n"
            "Create a new project or open an existing project."
        );

        SendMessageA(g_assetList, LB_RESETCONTENT, 0, 0);
        return;
    }

    sprintf(
        info,
        "Project: %s\r\n\r\n"
        "Resolution: %d x %d cells\r\n"
        "Pixel Size: %d x %d\r\n"
        "Grid Cell: %d x %d\r\n"
        "Steps Per Second: %d\r\n\r\n"
        "Author: %s\r\n"
        "Version: %s\r\n\r\n"
        "Assets: %d\r\n"
        "Scenes: %d\r\n"
        "Objects: %d",
        g_project.name,
        g_project.width,
        g_project.height,
        g_project.width * g_project.gridSize,
        g_project.height * g_project.gridSize,
        g_project.gridSize,
        g_project.gridSize,
        g_project.stepsPerSecond,
        g_project.author,
        g_project.version,
        g_project.assetCount,
        g_project.sceneCount,
        g_project.objectCount
    );

    SetWindowTextA(g_projectInfo, info);

    SendMessageA(g_assetList, LB_RESETCONTENT, 0, 0);

    selectedType = (int)SendMessageA(
        g_assetType,
        CB_GETCURSEL,
        0,
        0
    );

    for (i = 0; i < g_project.assetCount; i++)
    {
        BOOL showAsset;

        showAsset = FALSE;

        if (selectedType == 0)
            showAsset = TRUE;

        if (selectedType == 1 &&
            lstrcmpiA(g_project.assets[i].type, "Sprite") == 0)
            showAsset = TRUE;

        if (selectedType == 2 &&
            lstrcmpiA(g_project.assets[i].type, "Background") == 0)
            showAsset = TRUE;

        if (selectedType == 3 &&
            lstrcmpiA(g_project.assets[i].type, "Sound") == 0)
            showAsset = TRUE;

        if (selectedType == 4 &&
            lstrcmpiA(g_project.assets[i].type, "Object") == 0)
            showAsset = TRUE;

        if (showAsset)
        {
            sprintf(
                line,
                "%s - %s",
                g_project.assets[i].type,
                g_project.assets[i].name
            );

            SendMessageA(
                g_assetList,
                LB_ADDSTRING,
                0,
                (LPARAM)line
            );
        }
    }
}
