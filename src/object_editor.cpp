
#include "app.h"

#include <stdio.h>
#include <string.h>

static HWND g_objectList = NULL;
static HWND g_objectName = NULL;
static HWND g_objectX = NULL;
static HWND g_objectY = NULL;
static HWND g_objectSprite = NULL;
static HWND g_objectPreview = NULL;

static BOOL ObjectNameExists(const char *name)
{
    int i;

    for (i = 0; i < g_project.objectCount; i++)
    {
        if (lstrcmpiA(g_project.objects[i].name, name) == 0)
            return TRUE;
    }

    return FALSE;
}

static void LoadObjectFields(int index)
{
    char number[32];
    int i;

    if (index < 0 || index >= g_project.objectCount)
        return;

    SetWindowTextA(
        g_objectName,
        g_project.objects[index].name
    );

    sprintf(number, "%d", g_project.objects[index].defaultX);
    SetWindowTextA(g_objectX, number);

    sprintf(number, "%d", g_project.objects[index].defaultY);
    SetWindowTextA(g_objectY, number);

    SendMessageA(g_objectSprite, CB_RESETCONTENT, 0, 0);

    SendMessageA(
        g_objectSprite,
        CB_ADDSTRING,
        0,
        (LPARAM)"(No Sprite)"
    );

    for (i = 0; i < g_project.assetCount; i++)
    {
        if (lstrcmpiA(g_project.assets[i].type, "Sprite") == 0)
        {
            SendMessageA(
                g_objectSprite,
                CB_ADDSTRING,
                0,
                (LPARAM)g_project.assets[i].name
            );
        }
    }

    if (g_project.objects[index].hasSprite)
    {
        SendMessageA(
            g_objectSprite,
            CB_SELECTSTRING,
            (WPARAM)-1,
            (LPARAM)g_project.objects[index].spriteName
        );
    }
    else
    {
        SendMessageA(g_objectSprite, CB_SETCURSEL, 0, 0);
    }

    InvalidateRect(g_objectPreview, NULL, TRUE);
}

void CreateObjectEditor(HWND hwnd)
{
    CreateWindowExA(
        0,
        "STATIC",
        "Objects",
        WS_CHILD | WS_VISIBLE,
        0, 0, 150, 18,
        hwnd,
        NULL,
        g_instance,
        NULL
    );

    g_objectList = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "LISTBOX",
        "",
        WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL,
        0, 0, 170, 250,
        hwnd,
        (HMENU)ID_OBJECT_LIST,
        g_instance,
        NULL
    );

    CreateWindowExA(
        0,
        "STATIC",
        "Name:",
        WS_CHILD | WS_VISIBLE,
        0, 0, 50, 18,
        hwnd,
        NULL,
        g_instance,
        NULL
    );

    g_objectName = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "EDIT",
        "",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        0, 0, 200, 22,
        hwnd,
        (HMENU)ID_OBJECT_NAME,
        g_instance,
        NULL
    );

    CreateWindowExA(
        0,
        "STATIC",
        "Default X:",
        WS_CHILD | WS_VISIBLE,
        0, 0, 60, 18,
        hwnd,
        NULL,
        g_instance,
        NULL
    );

    g_objectX = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "EDIT",
        "0",
        WS_CHILD | WS_VISIBLE | ES_NUMBER,
        0, 0, 65, 22,
        hwnd,
        (HMENU)ID_OBJECT_X,
        g_instance,
        NULL
    );

    CreateWindowExA(
        0,
        "STATIC",
        "Default Y:",
        WS_CHILD | WS_VISIBLE,
        0, 0, 60, 18,
        hwnd,
        NULL,
        g_instance,
        NULL
    );

    g_objectY = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "EDIT",
        "0",
        WS_CHILD | WS_VISIBLE | ES_NUMBER,
        0, 0, 65, 22,
        hwnd,
        (HMENU)ID_OBJECT_Y,
        g_instance,
        NULL
    );

    CreateWindowExA(
        0,
        "STATIC",
        "Sprite:",
        WS_CHILD | WS_VISIBLE,
        0, 0, 60, 18,
        hwnd,
        NULL,
        g_instance,
        NULL
    );

    g_objectSprite = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "COMBOBOX",
        "",
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
        0, 0, 200, 150,
        hwnd,
        (HMENU)ID_OBJECT_SPRITE_LIST,
        g_instance,
        NULL
    );

    g_objectPreview = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "STATIC",
        "Sprite Preview",
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        0, 0, 180, 120,
        hwnd,
        (HMENU)ID_OBJECT_PREVIEW,
        g_instance,
        NULL
    );

    CreateWindowExA(
        0,
        "BUTTON",
        "Create Object",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 110, 26,
        hwnd,
        (HMENU)ID_OBJECT_CREATE,
        g_instance,
        NULL
    );

    CreateWindowExA(
        0,
        "BUTTON",
        "Delete Object",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 110, 26,
        hwnd,
        (HMENU)ID_OBJECT_DELETE,
        g_instance,
        NULL
    );

    CreateWindowExA(
        0,
        "BUTTON",
        "Apply Changes",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 110, 26,
        hwnd,
        (HMENU)ID_OBJECT_APPLY,
        g_instance,
        NULL
    );

    ShowWindow(g_objectList, SW_HIDE);
    ShowWindow(g_objectName, SW_HIDE);
    ShowWindow(g_objectX, SW_HIDE);
    ShowWindow(g_objectY, SW_HIDE);
    ShowWindow(g_objectSprite, SW_HIDE);
    ShowWindow(g_objectPreview, SW_HIDE);
}

void RefreshObjectEditor(void)
{
    int i;

    if (!g_objectList)
        return;

    SendMessageA(g_objectList, LB_RESETCONTENT, 0, 0);

    for (i = 0; i < g_project.objectCount; i++)
    {
        SendMessageA(
            g_objectList,
            LB_ADDSTRING,
            0,
            (LPARAM)g_project.objects[i].name
        );
    }

    if (g_project.selectedObject >= 0 &&
        g_project.selectedObject < g_project.objectCount)
    {
        SendMessageA(
            g_objectList,
            LB_SETCURSEL,
            g_project.selectedObject,
            0
        );

        LoadObjectFields(g_project.selectedObject);
    }
}

BOOL CreateObject(HWND hwnd)
{
    char name[128];

    if (!g_project.loaded)
        return FALSE;

    if (g_project.objectCount >= MAX_OBJECTS)
    {
        MessageBoxA(
            hwnd,
            "The project has reached its object limit.",
            APP_TITLE,
            MB_OK | MB_ICONWARNING
        );

        return FALSE;
    }

    memset(name, 0, sizeof(name));

    GetWindowTextA(g_objectName, name, sizeof(name));

    if (!name[0])
    {
        MessageBoxA(
            hwnd,
            "Enter an object name first.",
            APP_TITLE,
            MB_OK | MB_ICONINFORMATION
        );

        return FALSE;
    }

    if (ObjectNameExists(name))
    {
        MessageBoxA(
            hwnd,
            "An object with that name already exists.",
            APP_TITLE,
            MB_OK | MB_ICONWARNING
        );

        return FALSE;
    }

    memset(
        &g_project.objects[g_project.objectCount],
        0,
        sizeof(ObjectData)
    );

    lstrcpynA(
        g_project.objects[g_project.objectCount].name,
        name,
        sizeof(g_project.objects[g_project.objectCount].name)
    );

    g_project.objects[g_project.objectCount].defaultX = 0;
    g_project.objects[g_project.objectCount].defaultY = 0;
    g_project.objects[g_project.objectCount].hasSprite = FALSE;

    g_project.selectedObject = g_project.objectCount;
    g_project.objectCount++;

    g_project.dirty = TRUE;

    RefreshObjectEditor();

    SetStatus("Object created.");

    return TRUE;
}

void RenameObject(HWND hwnd)
{
    int selected;
    char name[128];

    selected = g_project.selectedObject;

    if (selected < 0 || selected >= g_project.objectCount)
        return;

    memset(name, 0, sizeof(name));
    GetWindowTextA(g_objectName, name, sizeof(name));

    if (!name[0])
        return;

    if (ObjectNameExists(name))
    {
        if (lstrcmpiA(name, g_project.objects[selected].name) != 0)
        {
            MessageBoxA(
                hwnd,
                "That object name is already in use.",
                APP_TITLE,
                MB_OK | MB_ICONWARNING
            );

            return;
        }
    }

    lstrcpynA(
        g_project.objects[selected].name,
        name,
        sizeof(g_project.objects[selected].name)
    );

    g_project.dirty = TRUE;

    RefreshObjectEditor();
}

void DeleteObject(HWND hwnd)
{
    int selected;
    int i;
    int j;

    selected = g_project.selectedObject;

    if (selected < 0 || selected >= g_project.objectCount)
        return;

    if (MessageBoxA(
        hwnd,
        "Delete this object definition?\n\n"
        "Placed instances using this object will also be removed.",
        APP_TITLE,
        MB_YESNO | MB_ICONWARNING
    ) != IDYES)
        return;

    for (i = 0; i < g_project.sceneCount; i++)
    {
        SceneData *scene = &g_project.scenes[i];

        j = 0;

        while (j < scene->objectCount)
        {
            if (lstrcmpiA(
                scene->objects[j].objectName,
                g_project.objects[selected].name
            ) == 0)
            {
                int k;

                for (k = j; k < scene->objectCount - 1; k++)
                    scene->objects[k] = scene->objects[k + 1];

                scene->objectCount--;
            }
            else
            {
                j++;
            }
        }
    }

    for (i = selected; i < g_project.objectCount - 1; i++)
        g_project.objects[i] = g_project.objects[i + 1];

    g_project.objectCount--;

    if (g_project.objectCount == 0)
        g_project.selectedObject = -1;
    else if (selected >= g_project.objectCount)
        g_project.selectedObject = g_project.objectCount - 1;

    g_project.dirty = TRUE;

    RefreshObjectEditor();
    RefreshSceneEditor();

    SetStatus("Object deleted.");
}

void EditObject(HWND hwnd)
{
    int selected;

    (void)hwnd;

    if (!g_objectList)
        return;

    selected = (int)SendMessageA(
        g_objectList,
        LB_GETCURSEL,
        0,
        0
    );

    if (selected == LB_ERR)
        return;

    g_project.selectedObject = selected;

    LoadObjectFields(selected);
}

void AssignObjectSprite(HWND hwnd)
{
    int selected;
    int spriteSelection;
    char spriteName[128];

    selected = g_project.selectedObject;

    if (selected < 0 || selected >= g_project.objectCount)
        return;

    spriteSelection = (int)SendMessageA(
        g_objectSprite,
        CB_GETCURSEL,
        0,
        0
    );

    if (spriteSelection == CB_ERR || spriteSelection == 0)
    {
        g_project.objects[selected].hasSprite = FALSE;
        g_project.objects[selected].spriteName[0] = '\0';
    }
    else
    {
        memset(spriteName, 0, sizeof(spriteName));

        SendMessageA(
            g_objectSprite,
            CB_GETLBTEXT,
            spriteSelection,
            (LPARAM)spriteName
        );

        lstrcpynA(
            g_project.objects[selected].spriteName,
            spriteName,
            sizeof(g_project.objects[selected].spriteName)
        );

        g_project.objects[selected].hasSprite = TRUE;
    }

    g_project.dirty = TRUE;

    InvalidateRect(g_objectPreview, NULL, TRUE);

    SetStatus("Object sprite assignment updated.");
}
