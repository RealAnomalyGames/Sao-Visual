
#include "app.h"
#include "../resources/resource.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void GetProjectFolder(const char *filePath, char *folder)
{
    char *slash;

    lstrcpynA(folder, filePath, MAX_PATH);

    slash = strrchr(folder, '\\');

    if (!slash)
        slash = strrchr(folder, '/');

    if (slash)
        *slash = '\0';
    else
        lstrcpyA(folder, ".");
}

static BOOL EnsureProjectFolders(const char *folder)
{
    char path[MAX_PATH];

    if (!CreateDirectoryA(folder, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS)
        return FALSE;

    sprintf(path, "%s\\assets", folder);
    if (!CreateDirectoryA(path, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS)
        return FALSE;

    sprintf(path, "%s\\assets\\sprites", folder);
    if (!CreateDirectoryA(path, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS)
        return FALSE;

    sprintf(path, "%s\\assets\\backgrounds", folder);
    if (!CreateDirectoryA(path, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS)
        return FALSE;

    sprintf(path, "%s\\assets\\sounds", folder);
    if (!CreateDirectoryA(path, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS)
        return FALSE;

    sprintf(path, "%s\\assets\\objects", folder);
    if (!CreateDirectoryA(path, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS)
        return FALSE;

    return TRUE;
}

static BOOL SaveProjectFile(const char *filePath)
{
    char folder[MAX_PATH];
    char number[32];
    char key[64];
    char value[MAX_PATH + 64];
    int i;

    GetProjectFolder(filePath, folder);

    if (!EnsureProjectFolders(folder))
    {
        MessageBoxA(
            g_mainWindow,
            "Unable to create the project asset folders.",
            APP_TITLE,
            MB_OK | MB_ICONERROR
        );

        return FALSE;
    }

    WritePrivateProfileStringA(
        "Project",
        "Name",
        g_project.name,
        filePath
    );

    sprintf(value, "%d", g_project.width);
    WritePrivateProfileStringA("Game", "GridWidth", value, filePath);

    sprintf(value, "%d", g_project.height);
    WritePrivateProfileStringA("Game", "GridHeight", value, filePath);

    sprintf(value, "%d", g_project.gridSize);
    WritePrivateProfileStringA("Game", "GridSize", value, filePath);

    sprintf(value, "%d", g_project.stepsPerSecond);
    WritePrivateProfileStringA("Game", "StepsPerSecond", value, filePath);

    WritePrivateProfileStringA(
        "Info", "Description", g_project.description, filePath
    );

    WritePrivateProfileStringA(
        "Info", "Author", g_project.author, filePath
    );

    WritePrivateProfileStringA(
        "Info", "Version", g_project.version, filePath
    );

    sprintf(value, "%d", g_project.assetCount);
    WritePrivateProfileStringA("Assets", "Count", value, filePath);

    for (i = 0; i < g_project.assetCount; i++)
    {
        sprintf(number, "%d", i);

        sprintf(key, "Type%s", number);
        WritePrivateProfileStringA(
            "Assets",
            key,
            g_project.assets[i].type,
            filePath
        );

        sprintf(key, "Name%s", number);
        WritePrivateProfileStringA(
            "Assets",
            key,
            g_project.assets[i].name,
            filePath
        );

        sprintf(key, "Path%s", number);
        WritePrivateProfileStringA(
            "Assets",
            key,
            g_project.assets[i].relativePath,
            filePath
        );
    }

    lstrcpynA(g_project.filePath, filePath, MAX_PATH);
    lstrcpynA(g_project.folder, folder, MAX_PATH);

    g_project.loaded = TRUE;
    g_project.dirty = FALSE;

    return TRUE;
}

static BOOL LoadProjectFile(const char *filePath)
{
    ProjectData loaded;
    char number[32];
    char key[64];
    char folder[MAX_PATH];
    int count;
    int i;

    memset(&loaded, 0, sizeof(loaded));

    if (GetFileAttributesA(filePath) == INVALID_FILE_ATTRIBUTES)
        return FALSE;

    GetPrivateProfileStringA(
        "Project", "Name", "",
        loaded.name, sizeof(loaded.name), filePath
    );

    if (loaded.name[0] == '\0')
        return FALSE;

    loaded.width = GetPrivateProfileIntA(
        "Game", "GridWidth", 20, filePath
    );

    loaded.height = GetPrivateProfileIntA(
        "Game", "GridHeight", 16, filePath
    );

    loaded.gridSize = GetPrivateProfileIntA(
        "Game", "GridSize", 20, filePath
    );

    loaded.stepsPerSecond = GetPrivateProfileIntA(
        "Game", "StepsPerSecond", 10, filePath
    );

    GetPrivateProfileStringA(
        "Info", "Description", "",
        loaded.description, sizeof(loaded.description), filePath
    );

    GetPrivateProfileStringA(
        "Info", "Author", "",
        loaded.author, sizeof(loaded.author), filePath
    );

    GetPrivateProfileStringA(
        "Info", "Version", "1.0",
        loaded.version, sizeof(loaded.version), filePath
    );

    if (loaded.width < 1 || loaded.width > 200 ||
        loaded.height < 1 || loaded.height > 200 ||
        loaded.gridSize < 1 || loaded.gridSize > 256 ||
        loaded.stepsPerSecond < 1 || loaded.stepsPerSecond > 1000)
        return FALSE;

    count = GetPrivateProfileIntA(
        "Assets", "Count", 0, filePath
    );

    if (count < 0)
        count = 0;

    if (count > MAX_ASSETS)
        count = MAX_ASSETS;

    loaded.assetCount = count;

    for (i = 0; i < count; i++)
    {
        sprintf(number, "%d", i);

        sprintf(key, "Type%s", number);
        GetPrivateProfileStringA(
            "Assets", key, "",
            loaded.assets[i].type,
            sizeof(loaded.assets[i].type),
            filePath
        );

        sprintf(key, "Name%s", number);
        GetPrivateProfileStringA(
            "Assets", key, "",
            loaded.assets[i].name,
            sizeof(loaded.assets[i].name),
            filePath
        );

        sprintf(key, "Path%s", number);
        GetPrivateProfileStringA(
            "Assets", key, "",
            loaded.assets[i].relativePath,
            sizeof(loaded.assets[i].relativePath),
            filePath
        );
    }

    GetProjectFolder(filePath, folder);

    lstrcpynA(loaded.filePath, filePath, MAX_PATH);
    lstrcpynA(loaded.folder, folder, MAX_PATH);

    loaded.loaded = TRUE;
    loaded.dirty = FALSE;

    g_project = loaded;

    return TRUE;
}

static BOOL ConfirmUnsavedChanges(HWND hwnd)
{
    int result;

    if (!g_project.loaded || !g_project.dirty)
        return TRUE;

    result = MessageBoxA(
        hwnd,
        "The current project has unsaved changes.\n\n"
        "Would you like to save them?",
        APP_TITLE,
        MB_YESNOCANCEL | MB_ICONWARNING
    );

    if (result == IDCANCEL)
        return FALSE;

    if (result == IDYES)
    {
        if (!SaveProject(hwnd, FALSE))
            return FALSE;
    }

    return TRUE;
}

BOOL NewProject(HWND hwnd)
{
    OPENFILENAMEA ofn;
    char filePath[MAX_PATH];
    char title[MAX_PATH];
    char folder[MAX_PATH];
    ProjectData previous;

    if (!ConfirmUnsavedChanges(hwnd))
        return FALSE;

    memset(&ofn, 0, sizeof(ofn));
    memset(filePath, 0, sizeof(filePath));

    lstrcpyA(title, "NewProject");

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter =
        "Sao Visual Project (*.svproj)\0*.svproj\0All Files (*.*)\0*.*\0\0";
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = "Create New Sao Visual Project";
    ofn.lpstrDefExt = "svproj";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT |
                OFN_HIDEREADONLY;

    if (!GetSaveFileNameA(&ofn))
        return FALSE;

    if (GetFileAttributesA(filePath) != INVALID_FILE_ATTRIBUTES)
    {
        MessageBoxA(
            hwnd,
            "A file already exists at that location.",
            APP_TITLE,
            MB_OK | MB_ICONWARNING
        );

        return FALSE;
    }

    GetProjectFolder(filePath, folder);

    memset(&g_project, 0, sizeof(g_project));

    lstrcpynA(g_project.name, title, sizeof(g_project.name));
    g_project.width = 20;
    g_project.height = 16;
    g_project.gridSize = 20;
    g_project.stepsPerSecond = 10;
    lstrcpyA(g_project.version, "1.0");
    g_project.loaded = TRUE;
    g_project.dirty = TRUE;

    if (!EnsureProjectFolders(folder))
    {
        MessageBoxA(
            hwnd,
            "Unable to create the project folders.",
            APP_TITLE,
            MB_OK | MB_ICONERROR
        );

        memset(&g_project, 0, sizeof(g_project));
        return FALSE;
    }

    lstrcpynA(g_project.filePath, filePath, MAX_PATH);
    lstrcpynA(g_project.folder, folder, MAX_PATH);

    ShowProjectProperties(hwnd);

    if (!g_project.name[0])
    {
        memset(&g_project, 0, sizeof(g_project));
        return FALSE;
    }

    if (!SaveProjectFile(filePath))
        return FALSE;

    RefreshWorkspace();
    SetStatus("New project created.");

    (void)previous;
    return TRUE;
}

BOOL OpenProject(HWND hwnd)
{
    OPENFILENAMEA ofn;
    char filePath[MAX_PATH];

    if (!ConfirmUnsavedChanges(hwnd))
        return FALSE;

    memset(&ofn, 0, sizeof(ofn));
    memset(filePath, 0, sizeof(filePath));

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter =
        "Sao Visual Project (*.svproj)\0*.svproj\0All Files (*.*)\0*.*\0\0";
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = "Open Sao Visual Project";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
                OFN_HIDEREADONLY;

    if (!GetOpenFileNameA(&ofn))
        return FALSE;

    if (!LoadProjectFile(filePath))
    {
        MessageBoxA(
            hwnd,
            "The selected file is not a valid Sao Visual project.",
            APP_TITLE,
            MB_OK | MB_ICONERROR
        );

        return FALSE;
    }

    RefreshWorkspace();
    SetStatus("Project opened.");

    return TRUE;
}

BOOL SaveProject(HWND hwnd, BOOL saveAs)
{
    OPENFILENAMEA ofn;
    char filePath[MAX_PATH];
    char oldFolder[MAX_PATH];
    int i;

    if (!g_project.loaded)
    {
        MessageBoxA(
            hwnd,
            "There is no project to save.",
            APP_TITLE,
            MB_OK | MB_ICONINFORMATION
        );

        return FALSE;
    }

    if (!saveAs && g_project.filePath[0])
    {
        if (!SaveProjectFile(g_project.filePath))
            return FALSE;

        RefreshWorkspace();
        SetStatus("Project saved.");

        return TRUE;
    }

    memset(&ofn, 0, sizeof(ofn));
    memset(filePath, 0, sizeof(filePath));

    lstrcpynA(filePath, g_project.name, MAX_PATH);

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter =
        "Sao Visual Project (*.svproj)\0*.svproj\0All Files (*.*)\0*.*\0\0";
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = "Save Sao Visual Project As";
    ofn.lpstrDefExt = "svproj";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT |
                OFN_HIDEREADONLY;

    if (!GetSaveFileNameA(&ofn))
        return FALSE;

    GetProjectFolder(filePath, oldFolder);

    if (!EnsureProjectFolders(oldFolder))
        return FALSE;

    /*
       When saving to another folder, copy the existing project assets.
       The asset paths are relative to the project folder.
    */
    if (g_project.folder[0] &&
        lstrcmpiA(g_project.folder, oldFolder) != 0)
    {
        for (i = 0; i < g_project.assetCount; i++)
        {
            char source[MAX_PATH];
            char destination[MAX_PATH];

            sprintf(
                source,
                "%s\\%s",
                g_project.folder,
                g_project.assets[i].relativePath
            );

            sprintf(
                destination,
                "%s\\%s",
                oldFolder,
                g_project.assets[i].relativePath
            );

            CopyFileA(source, destination, FALSE);
        }
    }

    if (!SaveProjectFile(filePath))
        return FALSE;

    RefreshWorkspace();
    SetStatus("Project saved to new location.");

    return TRUE;
}

static BOOL ReadDialogText(HWND dialog, int control, char *buffer, int size)
{
    GetDlgItemTextA(dialog, control, buffer, size);
    return TRUE;
}

static BOOL PropertiesDialogProcedure(
    HWND dialog,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
)
{
    (void)lParam;

    switch (message)
    {
        case WM_INITDIALOG:
        {
            char number[32];

            SetDlgItemTextA(dialog, IDC_PROP_NAME, g_project.name);

            sprintf(number, "%d", g_project.width);
            SetDlgItemTextA(dialog, IDC_PROP_WIDTH, number);

            sprintf(number, "%d", g_project.height);
            SetDlgItemTextA(dialog, IDC_PROP_HEIGHT, number);

            sprintf(number, "%d", g_project.gridSize);
            SetDlgItemTextA(dialog, IDC_PROP_GRID, number);

            sprintf(number, "%d", g_project.stepsPerSecond);
            SetDlgItemTextA(dialog, IDC_PROP_STEPS, number);

            SetDlgItemTextA(dialog, IDC_PROP_AUTHOR, g_project.author);
            SetDlgItemTextA(dialog, IDC_PROP_VERSION, g_project.version);
            SetDlgItemTextA(dialog, IDC_PROP_DESC, g_project.description);

            return TRUE;
        }

        case WM_COMMAND:
        {
            if (LOWORD(wParam) == IDOK)
            {
                char number[32];
                int width;
                int height;
                int grid;
                int steps;

                GetDlgItemTextA(
                    dialog, IDC_PROP_WIDTH, number, sizeof(number)
                );
                width = atoi(number);

                GetDlgItemTextA(
                    dialog, IDC_PROP_HEIGHT, number, sizeof(number)
                );
                height = atoi(number);

                GetDlgItemTextA(
                    dialog, IDC_PROP_GRID, number, sizeof(number)
                );
                grid = atoi(number);

                GetDlgItemTextA(
                    dialog, IDC_PROP_STEPS, number, sizeof(number)
                );
                steps = atoi(number);

                if (width < 1 || width > 200 ||
                    height < 1 || height > 200 ||
                    grid < 1 || grid > 256 ||
                    steps < 1 || steps > 1000)
                {
                    MessageBoxA(
                        dialog,
                        "Please enter valid values.\n\n"
                        "Grid width and height: 1 to 200\n"
                        "Grid cell size: 1 to 256\n"
                        "Steps per second: 1 to 1000",
                        APP_TITLE,
                        MB_OK | MB_ICONWARNING
                    );

                    return TRUE;
                }

                ReadDialogText(
                    dialog, IDC_PROP_NAME,
                    g_project.name, sizeof(g_project.name)
                );

                if (!g_project.name[0])
                {
                    MessageBoxA(
                        dialog,
                        "Please enter a project name.",
                        APP_TITLE,
                        MB_OK | MB_ICONWARNING
                    );

                    return TRUE;
                }

                g_project.width = width;
                g_project.height = height;
                g_project.gridSize = grid;
                g_project.stepsPerSecond = steps;

                ReadDialogText(
                    dialog, IDC_PROP_AUTHOR,
                    g_project.author, sizeof(g_project.author)
                );

                ReadDialogText(
                    dialog, IDC_PROP_VERSION,
                    g_project.version, sizeof(g_project.version)
                );

                ReadDialogText(
                    dialog, IDC_PROP_DESC,
                    g_project.description, sizeof(g_project.description)
                );

                g_project.dirty = TRUE;

                EndDialog(dialog, IDOK);
                return TRUE;
            }

            if (LOWORD(wParam) == IDCANCEL)
            {
                EndDialog(dialog, IDCANCEL);
                return TRUE;
            }

            break;
        }
    }

    return FALSE;
}

void ShowProjectProperties(HWND hwnd)
{
    if (!g_project.loaded)
    {
        MessageBoxA(
            hwnd,
            "Create or open a project first.",
            APP_TITLE,
            MB_OK | MB_ICONINFORMATION
        );

        return;
    }

    if (DialogBoxParamA(
        g_instance,
        MAKEINTRESOURCEA(IDD_PROPERTIES),
        hwnd,
        (DLGPROC)PropertiesDialogProcedure,
        0
    ) == -1)
    {
        MessageBoxA(
            hwnd,
            "Unable to open the project properties dialog.",
            APP_TITLE,
            MB_OK | MB_ICONERROR
        );

        return;
    }

    RefreshWorkspace();
}

void CreateApplicationMenu(HWND hwnd)
{
    HMENU menu;
    HMENU fileMenu;
    HMENU projectMenu;
    HMENU assetMenu;
    HMENU helpMenu;

    menu = CreateMenu();

    fileMenu = CreatePopupMenu();
    AppendMenuA(fileMenu, MF_STRING, ID_FILE_NEW, "&New Project...");
    AppendMenuA(fileMenu, MF_STRING, ID_FILE_OPEN, "&Open Project...");
    AppendMenuA(fileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(fileMenu, MF_STRING, ID_FILE_SAVE, "&Save");
    AppendMenuA(fileMenu, MF_STRING, ID_FILE_SAVEAS, "Save &As...");
    AppendMenuA(fileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(fileMenu, MF_STRING, ID_FILE_EXIT, "E&xit");

    projectMenu = CreatePopupMenu();
    AppendMenuA(
        projectMenu,
        MF_STRING,
        ID_PROJECT_PROP,
        "&Properties..."
    );

    assetMenu = CreatePopupMenu();
    AppendMenuA(
        assetMenu,
        MF_STRING,
        ID_ASSET_IMPORT,
        "&Import Asset..."
    );
    AppendMenuA(
        assetMenu,
        MF_STRING,
        ID_ASSET_REMOVE,
        "&Remove Selected Asset"
    );

    helpMenu = CreatePopupMenu();
    AppendMenuA(helpMenu, MF_STRING, ID_HELP_ABOUT, "&About Sao Visual");

    AppendMenuA(menu, MF_POPUP, (UINT_PTR)fileMenu, "&File");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)projectMenu, "&Project");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)assetMenu, "&Assets");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)helpMenu, "&Help");

    SetMenu(hwnd, menu);
}

void ShowAbout(HWND hwnd)
{
    MessageBoxA(
        hwnd,
        "Sao Visual\n"
        "Version 0.2.0\n\n"
        "A lightweight visual 2D game development framework.\n\n"
        "Copyright (C) 2026 Neptune-Sao Corporation.\n"
        "All Rights Reserved.",
        "About Sao Visual",
        MB_OK | MB_ICONINFORMATION
    );
}
