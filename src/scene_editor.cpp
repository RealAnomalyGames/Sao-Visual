
#include "app.h"

#include <stdio.h>
#include <string.h>

static HWND g_sceneList = NULL;
static HWND g_sceneCanvas = NULL;
static HWND g_sceneBackground = NULL;

static int g_selectedPlacedObject = -1;

static BOOL SceneNameExists(const char *name)
{
    int i;

    for (i = 0; i < g_project.sceneCount; i++)
    {
        if (lstrcmpiA(g_project.scenes[i].name, name) == 0)
            return TRUE;
    }

    return FALSE;
}

static int FindObject(const char *name)
{
    int i;

    for (i = 0; i < g_project.objectCount; i++)
    {
        if (lstrcmpiA(g_project.objects[i].name, name) == 0)
            return i;
    }

    return -1;
}

static BOOL PromptForName(
    HWND hwnd,
    const char *title,
    char *output,
    int outputSize
)
{
    char value[128];

    memset(value, 0, sizeof(value));

    if (!GetWindowTextA(hwnd, value, sizeof(value)))
        return FALSE;

    lstrcpynA(output, value, outputSize);

    return output[0] != '\0';
}

/* Create the scene editor controls. */
void CreateSceneEditor(HWND hwnd)
{
    g_sceneList = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "LISTBOX",
        "",
        WS_CHILD | WS_VISIBLE | LBS_NOTIFY |
        WS_VSCROLL,
        0, 0, 180, 300,
        hwnd,
        (HMENU)ID_SCENE_LIST,
        g_instance,
        NULL
    );

    g_sceneCanvas = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "STATIC",
        "",
        WS_CHILD | WS_VISIBLE | SS_NOTIFY,
        0, 0, 400, 320,
        hwnd,
        (HMENU)ID_SCENE_CANVAS,
        g_instance,
        NULL
    );

    g_sceneBackground = CreateWindowExA(
        0,
        "BUTTON",
        "Set Background",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 110, 26,
        hwnd,
        (HMENU)ID_SCENE_BG_BTN,
        g_instance,
        NULL
    );

    ShowWindow(g_sceneList, SW_HIDE);
    ShowWindow(g_sceneCanvas, SW_HIDE);
    ShowWindow(g_sceneBackground, SW_HIDE);
}

/* Refresh the scene list and canvas. */
void RefreshSceneEditor(void)
{
    int i;
    int selected;

    if (!g_sceneList)
        return;

    SendMessageA(g_sceneList, LB_RESETCONTENT, 0, 0);

    for (i = 0; i < g_project.sceneCount; i++)
    {
        SendMessageA(
            g_sceneList,
            LB_ADDSTRING,
            0,
            (LPARAM)g_project.scenes[i].name
        );
    }

    selected = g_project.selectedScene;

    if (selected >= 0 && selected < g_project.sceneCount)
    {
        SendMessageA(
            g_sceneList,
            LB_SETCURSEL,
            selected,
            0
        );
    }

    UpdateSceneCanvas(g_mainWindow);
}

/* Draw the selected scene grid. */
void UpdateSceneCanvas(HWND hwnd)
{
    HDC dc;
    PAINTSTRUCT ps;
    RECT rc;
    HPEN gridPen;
    HPEN oldPen;
    int cell;
    int x;
    int y;
    int width;
    int height;

    (void)hwnd;

    if (!g_sceneCanvas)
        return;

    InvalidateRect(g_sceneCanvas, NULL, TRUE);

    dc = BeginPaint(g_sceneCanvas, &ps);

    GetClientRect(g_sceneCanvas, &rc);

    width = rc.right;
    height = rc.bottom;

    cell = g_project.gridSize;

    if (cell <= 0)
        cell = 20;

    FillRect(
        dc,
        &rc,
        (HBRUSH)(COLOR_WINDOW + 1)
    );

    gridPen = CreatePen(PS_SOLID, 1, RGB(210, 210, 210));
    oldPen = (HPEN)SelectObject(dc, gridPen);

    for (x = 0; x <= width; x += cell)
    {
        MoveToEx(dc, x, 0, NULL);
        LineTo(dc, x, height);
    }

    for (y = 0; y <= height; y += cell)
    {
        MoveToEx(dc, 0, y, NULL);
        LineTo(dc, width, y);
    }

    SelectObject(dc, oldPen);
    DeleteObject(gridPen);

    EndPaint(g_sceneCanvas, &ps);
}

/* Create a scene. */
BOOL CreateScene(HWND hwnd)
{
    char name[128];

    if (!g_project.loaded)
        return FALSE;

    if (g_project.sceneCount >= MAX_SCENES)
    {
        MessageBoxA(
            hwnd,
            "The project has reached its scene limit.",
            APP_TITLE,
            MB_OK | MB_ICONWARNING
        );

        return FALSE;
    }

    memset(name, 0, sizeof(name));

    if (!PromptForName(hwnd, "Scene Name", name, sizeof(name)))
    {
        MessageBoxA(
            hwnd,
            "A scene name is required.",
            APP_TITLE,
            MB_OK | MB_ICONINFORMATION
        );

        return FALSE;
    }

    if (SceneNameExists(name))
    {
        MessageBoxA(
            hwnd,
            "A scene with that name already exists.",
            APP_TITLE,
            MB_OK | MB_ICONWARNING
        );

        return FALSE;
    }

    memset(
        &g_project.scenes[g_project.sceneCount],
        0,
        sizeof(SceneData)
    );

    lstrcpynA(
        g_project.scenes[g_project.sceneCount].name,
        name,
        sizeof(g_project.scenes[g_project.sceneCount].name)
    );

    g_project.selectedScene = g_project.sceneCount;
    g_project.sceneCount++;

    g_project.dirty = TRUE;

    RefreshSceneEditor();

    SetStatus("Scene created.");

    return TRUE;
}

/* Rename selected scene. */
void RenameScene(HWND hwnd)
{
    int selected;
    char name[128];

    selected = g_project.selectedScene;

    if (selected < 0 || selected >= g_project.sceneCount)
        return;

    memset(name, 0, sizeof(name));

    if (!PromptForName(hwnd, "New Scene Name", name, sizeof(name)))
        return;

    if (SceneNameExists(name))
    {
        MessageBoxA(
            hwnd,
            "That scene name is already in use.",
            APP_TITLE,
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    lstrcpynA(
        g_project.scenes[selected].name,
        name,
        sizeof(g_project.scenes[selected].name)
    );

    g_project.dirty = TRUE;

    RefreshSceneEditor();
}

/* Delete selected scene. */
void DeleteScene(HWND hwnd)
{
    int selected;
    int i;

    selected = g_project.selectedScene;

    if (selected < 0 || selected >= g_project.sceneCount)
        return;

    if (MessageBoxA(
        hwnd,
        "Delete the selected scene?",
        APP_TITLE,
        MB_YESNO | MB_ICONWARNING
    ) != IDYES)
        return;

    for (i = selected; i < g_project.sceneCount - 1; i++)
        g_project.scenes[i] = g_project.scenes[i + 1];

    g_project.sceneCount--;

    if (g_project.sceneCount == 0)
        g_project.selectedScene = -1;
    else if (selected >= g_project.sceneCount)
        g_project.selectedScene = g_project.sceneCount - 1;

    g_selectedPlacedObject = -1;

    g_project.dirty = TRUE;

    RefreshSceneEditor();

    SetStatus("Scene deleted.");
}

/* Select/open the highlighted scene. */
void OpenScene(HWND hwnd)
{
    int selected;

    (void)hwnd;

    if (!g_sceneList)
        return;

    selected = (int)SendMessageA(
        g_sceneList,
        LB_GETCURSEL,
        0,
        0
    );

    if (selected == LB_ERR)
        return;

    g_project.selectedScene = selected;
    g_selectedPlacedObject = -1;

    RefreshSceneEditor();
}

/* Assign a background asset to the selected scene. */
void AssignSceneBackground(HWND hwnd)
{
    int selected;
    int i;
    char choices[4096];
    char message[4600];
    int count;

    selected = g_project.selectedScene;

    if (selected < 0 || selected >= g_project.sceneCount)
        return;

    choices[0] = '\0';
    count = 0;

    for (i = 0; i < g_project.assetCount; i++)
    {
        if (lstrcmpiA(g_project.assets[i].type, "Background") == 0)
        {
            if (count > 0)
                lstrcatA(choices, "\n");

            lstrcatA(choices, g_project.assets[i].name);
            count++;
        }
    }

    if (count == 0)
    {
        MessageBoxA(
            hwnd,
            "Import a background asset before assigning one.",
            APP_TITLE,
            MB_OK | MB_ICONINFORMATION
        );

        return;
    }

    wsprintfA(
        message,
        "Available backgrounds:\n\n%s\n\n"
        "Enter the background name in the next dialog.",
        choices
    );

    MessageBoxA(
        hwnd,
        message,
        "Scene Backgrounds",
        MB_OK | MB_ICONINFORMATION
    );

    /* The selected background is set by the object/background
       selection dialog implemented in the following batch. */
    SetStatus("Choose a background asset to assign.");
}

/* Place an object in the selected scene. */
void PlaceObjectInScene(
    HWND hwnd,
    int objectIndex,
    int x,
    int y
)
{
    SceneData *scene;
    SceneObject *placed;

    if (!g_project.loaded)
        return;

    if (g_project.selectedScene < 0 ||
        g_project.selectedScene >= g_project.sceneCount)
        return;

    if (objectIndex < 0 || objectIndex >= g_project.objectCount)
        return;

    scene = &g_project.scenes[g_project.selectedScene];

    if (scene->objectCount >= MAX_SCENE_OBJECTS)
    {
        MessageBoxA(
            hwnd,
            "This scene has reached its object limit.",
            APP_TITLE,
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    placed = &scene->objects[scene->objectCount];

    lstrcpynA(
        placed->objectName,
        g_project.objects[objectIndex].name,
        sizeof(placed->objectName)
    );

    placed->x = x;
    placed->y = y;

    scene->objectCount++;

    g_project.dirty = TRUE;

    UpdateSceneCanvas(hwnd);

    SetStatus("Object placed in scene.");
}

/* Remove selected placed object. */
void RemoveSelectedSceneObject(HWND hwnd)
{
    SceneData *scene;
    int i;

    if (g_project.selectedScene < 0 ||
        g_project.selectedScene >= g_project.sceneCount)
        return;

    scene = &g_project.scenes[g_project.selectedScene];

    if (g_selectedPlacedObject < 0 ||
        g_selectedPlacedObject >= scene->objectCount)
    {
        MessageBoxA(
            hwnd,
            "Select a placed object first.",
            APP_TITLE,
            MB_OK | MB_ICONINFORMATION
        );

        return;
    }

    for (i = g_selectedPlacedObject;
         i < scene->objectCount - 1;
         i++)
    {
        scene->objects[i] = scene->objects[i + 1];
    }

    scene->objectCount--;
    g_selectedPlacedObject = -1;

    g_project.dirty = TRUE;

    UpdateSceneCanvas(hwnd);

    SetStatus("Placed object removed.");
}
