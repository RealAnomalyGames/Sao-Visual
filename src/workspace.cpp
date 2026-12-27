
#include "app.h"

#include <stdio.h>
#include <string.h>

/* Workspace layout */
#define WORKSPACE_MARGIN 8
#define INFO_HEIGHT      112
#define TYPE_HEIGHT      240

static int g_workspaceWidth = 0;
static int g_workspaceHeight = 0;

static const char *GetFileName(const char *path)
{
    const char *name;
    const char *slash;

    name = strrchr(path, '\\');
    slash = strrchr(path, '/');

    if (!name || (slash && slash > name))
        name = slash;

    if (name)
        return name + 1;

    return path;
}

static BOOL HasExtension(const char *path, const char *extension)
{
    const char *dot;

    dot = strrchr(path, '.');

    if (!dot)
        return FALSE;

    return lstrcmpiA(dot, extension) == 0;
}

static BOOL GetAssetDirectory(
    const char *type,
    char *directory
)
{
    if (lstrcmpiA(type, "Sprite") == 0)
        lstrcpyA(directory, "assets\\sprites");

    else if (lstrcmpiA(type, "Background") == 0)
        lstrcpyA(directory, "assets\\backgrounds");

    else if (lstrcmpiA(type, "Sound") == 0)
        lstrcpyA(directory, "assets\\sounds");

    else if (lstrcmpiA(type, "Object") == 0)
        lstrcpyA(directory, "assets\\objects");

    else
        return FALSE;

    return TRUE;
}

static BOOL AssetIsVisible(int index, int selectedType)
{
    if (selectedType == 0)
        return TRUE;

    if (selectedType == 1)
        return lstrcmpiA(g_project.assets[index].type, "Sprite") == 0;

    if (selectedType == 2)
        return lstrcmpiA(g_project.assets[index].type, "Background") == 0;

    if (selectedType == 3)
        return lstrcmpiA(g_project.assets[index].type, "Sound") == 0;

    if (selectedType == 4)
        return lstrcmpiA(g_project.assets[index].type, "Object") == 0;

    return FALSE;
}

void CreateWorkspace(HWND hwnd)
{
    RECT client;
    int width;
    int height;

    GetClientRect(hwnd, &client);

    width = client.right - client.left;
    height = client.bottom - client.top;

    g_projectInfo = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "STATIC",
        "No project open",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        WORKSPACE_MARGIN,
        WORKSPACE_MARGIN,
        width - WORKSPACE_MARGIN * 2,
        INFO_HEIGHT,
        hwnd,
        (HMENU)ID_PROJECT_INFO,
        g_instance,
        NULL
    );

    g_assetType = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "COMBOBOX",
        "",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL |
        CBS_DROPDOWNLIST | WS_TABSTOP,
        WORKSPACE_MARGIN,
        INFO_HEIGHT + WORKSPACE_MARGIN * 2,
        width - WORKSPACE_MARGIN * 2,
        200,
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
        WS_CHILD | WS_VISIBLE | WS_VSCROLL |
        LBS_NOTIFY | LBS_HASSTRINGS | WS_TABSTOP,
        WORKSPACE_MARGIN,
        INFO_HEIGHT + TYPE_HEIGHT,
        width - WORKSPACE_MARGIN * 2,
        height - INFO_HEIGHT - TYPE_HEIGHT - WORKSPACE_MARGIN * 2,
        hwnd,
        (HMENU)ID_ASSET_LIST,
        g_instance,
        NULL
    );

    g_status = CreateWindowExA(
        0,
        "STATIC",
        "Ready.",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        WORKSPACE_MARGIN,
        height - 22,
        width - WORKSPACE_MARGIN * 2,
        18,
        hwnd,
        (HMENU)ID_STATUS,
        g_instance,
        NULL
    );

    g_workspaceWidth = width;
    g_workspaceHeight = height;

    RefreshWorkspace();
}

void UpdateLayout(HWND hwnd)
{
    RECT client;
    int width;
    int height;
    int listTop;
    int listHeight;

    GetClientRect(hwnd, &client);

    width = client.right - client.left;
    height = client.bottom - client.top;

    listTop = INFO_HEIGHT + TYPE_HEIGHT;
    listHeight = height - listTop - 30;

    if (listHeight < 40)
        listHeight = 40;

    if (g_projectInfo)
    {
        MoveWindow(
            g_projectInfo,
            WORKSPACE_MARGIN,
            WORKSPACE_MARGIN,
            width - WORKSPACE_MARGIN * 2,
            INFO_HEIGHT,
            TRUE
        );
    }

    if (g_assetType)
    {
        MoveWindow(
            g_assetType,
            WORKSPACE_MARGIN,
            INFO_HEIGHT + WORKSPACE_MARGIN * 2,
            width - WORKSPACE_MARGIN * 2,
            200,
            TRUE
        );
    }

    if (g_assetList)
    {
        MoveWindow(
            g_assetList,
            WORKSPACE_MARGIN,
            listTop,
            width - WORKSPACE_MARGIN * 2,
            listHeight,
            TRUE
        );
    }

    if (g_status)
    {
        MoveWindow(
            g_status,
            WORKSPACE_MARGIN,
            height - 22,
            width - WORKSPACE_MARGIN * 2,
            18,
            TRUE
        );
    }

    g_workspaceWidth = width;
    g_workspaceHeight = height;
}

void SetStatus(const char *message)
{
    if (g_status)
    {
        SetWindowTextA(
            g_status,
            message ? message : ""
        );
    }
}

void RefreshWorkspace(void)
{
    char information[1024];
    char line[256];
    int selectedType;
    int i;

    if (!g_projectInfo || !g_assetType || !g_assetList)
        return;

    SendMessageA(g_assetList, LB_RESETCONTENT, 0, 0);

    if (!g_project.loaded)
    {
        SetWindowTextA(g_projectInfo, "No project open");

        EnableWindow(g_assetType, FALSE);
        EnableWindow(g_assetList, FALSE);

        return;
    }

    EnableWindow(g_assetType, TRUE);
    EnableWindow(g_assetList, TRUE);

    sprintf(
        information,
        "Project: %s\n"
        "Resolution: %d x %d cells (%d x %d pixels)\n"
        "Grid Size: %d x %d pixels\n"
        "Steps per Second: %d\n"
        "Scenes: %d\n"
        "Objects: %d\n"
        "Assets: %d\n"
        "Author: %s\n"
        "Version: %s",
        g_project.name,
        g_project.width,
        g_project.height,
        g_project.width * g_project.gridSize,
        g_project.height * g_project.gridSize,
        g_project.gridSize,
        g_project.gridSize,
        g_project.stepsPerSecond,
        g_project.sceneCount,
        g_project.objectCount,
        g_project.assetCount,
        g_project.author,
        g_project.version
    );

    SetWindowTextA(g_projectInfo, information);

    selectedType = (int)SendMessageA(
        g_assetType,
        CB_GETCURSEL,
        0,
        0
    );

    if (selectedType == CB_ERR)
        selectedType = 0;

    for (i = 0; i < g_project.assetCount; i++)
    {
        if (AssetIsVisible(i, selectedType))
        {
            sprintf(
                line,
                "%s  [%s]",
                g_project.assets[i].name,
                g_project.assets[i].type
            );

            SendMessageA(
                g_assetList,
                LB_ADDSTRING,
                0,
                (LPARAM)line
            );
        }
    }

    if (g_project.dirty)
        SetStatus("Project modified.");
    else
        SetStatus("Project loaded.");

    RefreshSceneEditor();
    RefreshObjectEditor();
}

void ImportAsset(HWND hwnd)
{
    OPENFILENAMEA ofn;
    char source[MAX_PATH];
    char destination[MAX_PATH];
    char directory[MAX_PATH];
    char relativePath[MAX_PATH];
    char name[MAX_PATH];
    char type[24];
    const char *filename;
    const char *dot;
    int answer;

    if (!g_project.loaded)
    {
        MessageBoxA(
            hwnd,
            "Create or open a project before importing assets.",
            APP_TITLE,
            MB_OK | MB_ICONINFORMATION
        );

        return;
    }

    if (g_project.assetCount >= MAX_ASSETS)
    {
        MessageBoxA(
            hwnd,
            "The project has reached its asset limit.",
            APP_TITLE,
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    memset(&ofn, 0, sizeof(ofn));
    memset(source, 0, sizeof(source));

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;

    ofn.lpstrFilter =
        "Supported Assets (*.bmp;*.gif;*.wav)\0*.bmp;*.gif;*.wav\0"
        "Bitmap Images (*.bmp)\0*.bmp\0"
        "GIF Images (*.gif)\0*.gif\0"
        "Wave Audio (*.wav)\0*.wav\0"
        "All Files (*.*)\0*.*\0\0";

    ofn.lpstrFile = source;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = "Import Asset";
    ofn.Flags = OFN_FILEMUSTEXIST |
                OFN_PATHMUSTEXIST |
                OFN_HIDEREADONLY;

    if (!GetOpenFileNameA(&ofn))
        return;

    if (HasExtension(source, ".wav"))
    {
        lstrcpyA(type, "Sound");
    }
    else if (HasExtension(source, ".bmp") ||
             HasExtension(source, ".gif"))
    {
        answer = MessageBoxA(
            hwnd,
            "Import this image as a Sprite?\n\n"
            "Choose Yes for Sprite or No for Background.",
            "Select Asset Type",
            MB_YESNOCANCEL | MB_ICONQUESTION
        );

        if (answer == IDCANCEL)
            return;

        if (answer == IDYES)
            lstrcpyA(type, "Sprite");
        else
            lstrcpyA(type, "Background");
    }
    else
    {
        MessageBoxA(
            hwnd,
            "Unsupported asset format.\n\n"
            "M3 supports BMP, GIF, and WAV files.",
            APP_TITLE,
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    if (!GetAssetDirectory(type, directory))
        return;

    filename = GetFileName(source);

    if (lstrlenA(filename) >= MAX_PATH)
        return;

    lstrcpynA(name, filename, MAX_PATH);

    dot = strrchr(name, '.');

    if (dot)
        name[dot - name] = '\0';

    if (!name[0])
        lstrcpyA(name, "Asset");

    sprintf(
        relativePath,
        "%s\\%s",
        directory,
        filename
    );

    sprintf(
        destination,
        "%s\\%s",
        g_project.folder,
        relativePath
    );

    if (GetFileAttributesA(destination) != INVALID_FILE_ATTRIBUTES)
    {
        MessageBoxA(
            hwnd,
            "An asset with this filename already exists in that folder.\n\n"
            "Rename the original file and try again.",
            APP_TITLE,
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    if (!CopyFileA(source, destination, TRUE))
    {
        MessageBoxA(
            hwnd,
            "Unable to copy the asset into the project.",
            APP_TITLE,
            MB_OK | MB_ICONERROR
        );

        return;
    }

    lstrcpynA(
        g_project.assets[g_project.assetCount].type,
        type,
        sizeof(g_project.assets[g_project.assetCount].type)
    );

    lstrcpynA(
        g_project.assets[g_project.assetCount].name,
        name,
        sizeof(g_project.assets[g_project.assetCount].name)
    );

    lstrcpynA(
        g_project.assets[g_project.assetCount].relativePath,
        relativePath,
        sizeof(g_project.assets[g_project.assetCount].relativePath)
    );

    g_project.assetCount++;
    g_project.dirty = TRUE;

    RefreshWorkspace();
    SetStatus("Asset imported successfully.");
}

void RemoveSelectedAsset(HWND hwnd)
{
    int selected;
    int selectedType;
    int visibleIndex;
    int i;
    int assetIndex;

    if (!g_project.loaded)
        return;

    selected = (int)SendMessageA(
        g_assetList,
        LB_GETCURSEL,
        0,
        0
    );

    if (selected == LB_ERR)
    {
        MessageBoxA(
            hwnd,
            "Select an asset to remove.",
            APP_TITLE,
            MB_OK | MB_ICONINFORMATION
        );

        return;
    }

    selectedType = (int)SendMessageA(
        g_assetType,
        CB_GETCURSEL,
        0,
        0
    );

    visibleIndex = 0;
    assetIndex = -1;

    for (i = 0; i < g_project.assetCount; i++)
    {
        if (AssetIsVisible(i, selectedType))
        {
            if (visibleIndex == selected)
            {
                assetIndex = i;
                break;
            }

            visibleIndex++;
        }
    }

    if (assetIndex < 0)
        return;

    {
        char message[MAX_PATH + 128];
        int answer;

        sprintf(
            message,
            "Remove the asset \"%s\"?\n\n"
            "The asset file will also be deleted from the project folder.",
            g_project.assets[assetIndex].name
        );

        answer = MessageBoxA(
            hwnd,
            message,
            "Remove Asset",
            MB_YESNO | MB_ICONWARNING
        );

        if (answer != IDYES)
            return;
    }

    {
        char fullPath[MAX_PATH];

        sprintf(
            fullPath,
            "%s\\%s",
            g_project.folder,
            g_project.assets[assetIndex].relativePath
        );

        if (!DeleteFileA(fullPath))
        {
            MessageBoxA(
                hwnd,
                "Unable to delete the asset file.\n\n"
                "The asset has not been removed from the project.",
                APP_TITLE,
                MB_OK | MB_ICONERROR
            );

            return;
        }
    }

    for (i = assetIndex; i < g_project.assetCount - 1; i++)
    {
        g_project.assets[i] = g_project.assets[i + 1];
    }

    g_project.assetCount--;
    g_project.dirty = TRUE;

    RefreshWorkspace();
    SetStatus("Asset removed.");
}
