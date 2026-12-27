
#ifndef SAO_VISUAL_APP_H
#define SAO_VISUAL_APP_H

#include <windows.h>
#include <commdlg.h>

/* Application */
#define APP_CLASS "SaoVisualMainWindow"
#define APP_TITLE "Sao Visual"

/* File menu */
#define ID_FILE_NEW       1001
#define ID_FILE_OPEN      1002
#define ID_FILE_SAVE      1003
#define ID_FILE_SAVEAS    1004
#define ID_FILE_EXIT      1005

/* Help menu */
#define ID_HELP_ABOUT     1006

/* Project menu */
#define ID_PROJECT_PROP   1010

/* Asset menu */
#define ID_ASSET_IMPORT   1020
#define ID_ASSET_REMOVE   1021

/* Scene menu */
#define ID_SCENE_NEW      1030
#define ID_SCENE_RENAME   1031
#define ID_SCENE_DELETE   1032
#define ID_SCENE_OPEN     1033
#define ID_SCENE_BG       1034

/* Object menu */
#define ID_OBJECT_NEW     1040
#define ID_OBJECT_RENAME  1041
#define ID_OBJECT_DELETE  1042
#define ID_OBJECT_EDIT    1043
#define ID_OBJECT_SPRITE  1044

/* Toolbar */
#define ID_TOOL_NEW       1101
#define ID_TOOL_OPEN      1102
#define ID_TOOL_SAVE      1103
#define ID_TOOL_IMPORT    1104

/* Workspace controls */
#define ID_PROJECT_INFO   2001
#define ID_ASSET_TYPE     2002
#define ID_ASSET_LIST     2003
#define ID_STATUS         2004

/* Scene editor controls */
#define ID_SCENE_LIST     2100
#define ID_SCENE_CANVAS   2101
#define ID_SCENE_NEW_BTN  2102
#define ID_SCENE_DEL_BTN  2103
#define ID_SCENE_BG_BTN   2104

/* Object editor controls */
#define ID_OBJECT_LIST    2200
#define ID_OBJECT_SPRITE_LIST 2201
#define ID_OBJECT_NAME    2202
#define ID_OBJECT_X       2203
#define ID_OBJECT_Y       2204
#define ID_OBJECT_PREVIEW 2205
#define ID_OBJECT_CREATE  2206
#define ID_OBJECT_DELETE  2207
#define ID_OBJECT_APPLY   2208

/* Project properties dialog */
#define IDD_PROPERTIES    3001
#define IDC_PROP_NAME     3002
#define IDC_PROP_WIDTH    3003
#define IDC_PROP_HEIGHT   3004
#define IDC_PROP_GRID     3005
#define IDC_PROP_STEPS    3006
#define IDC_PROP_AUTHOR   3007
#define IDC_PROP_VERSION  3008
#define IDC_PROP_DESC     3009

/* Scene/object limits */
#define MAX_ASSETS        256
#define MAX_SCENES        128
#define MAX_OBJECTS       256
#define MAX_SCENE_OBJECTS 512

/* Asset information */
struct AssetEntry
{
    char type[24];
    char name[MAX_PATH];
    char relativePath[MAX_PATH];
};

/* Object definition */
struct ObjectData
{
    char name[128];
    char spriteName[128];
    int defaultX;
    int defaultY;
    BOOL hasSprite;
};

/* Placed object instance */
struct SceneObject
{
    char objectName[128];
    int x;
    int y;
};

/* Scene definition */
struct SceneData
{
    char name[128];
    char backgroundName[128];

    int objectCount;
    SceneObject objects[MAX_SCENE_OBJECTS];
};

/* Project information */
struct ProjectData
{
    BOOL loaded;
    BOOL dirty;

    char filePath[MAX_PATH];
    char folder[MAX_PATH];

    char name[128];

    int width;
    int height;
    int gridSize;
    int stepsPerSecond;

    char description[512];
    char author[128];
    char version[64];

    int assetCount;
    AssetEntry assets[MAX_ASSETS];

    int sceneCount;
    int selectedScene;
    SceneData scenes[MAX_SCENES];

    int objectCount;
    int selectedObject;
    ObjectData objects[MAX_OBJECTS];
};

/* Global application state */
extern HINSTANCE g_instance;
extern HWND g_mainWindow;

extern HWND g_projectInfo;
extern HWND g_assetType;
extern HWND g_assetList;
extern HWND g_status;

extern ProjectData g_project;

/* Window and interface */
void CreateApplicationMenu(HWND hwnd);
void CreateToolbar(HWND hwnd);
void CreateWorkspace(HWND hwnd);
void UpdateLayout(HWND hwnd);
void RefreshWorkspace(void);
void SetStatus(const char *message);

/* Project system */
BOOL NewProject(HWND hwnd);
BOOL OpenProject(HWND hwnd);
BOOL SaveProject(HWND hwnd, BOOL saveAs);
void ShowProjectProperties(HWND hwnd);

/* Asset management */
void ImportAsset(HWND hwnd);
void RemoveSelectedAsset(HWND hwnd);

/* Scene editor */
void CreateSceneEditor(HWND hwnd);
void RefreshSceneEditor(void);
void UpdateSceneCanvas(HWND hwnd);
BOOL CreateScene(HWND hwnd);
void RenameScene(HWND hwnd);
void DeleteScene(HWND hwnd);
void OpenScene(HWND hwnd);
void AssignSceneBackground(HWND hwnd);

/* Object editor */
void CreateObjectEditor(HWND hwnd);
void RefreshObjectEditor(void);
BOOL CreateObject(HWND hwnd);
void RenameObject(HWND hwnd);
void DeleteObject(HWND hwnd);
void EditObject(HWND hwnd);
void AssignObjectSprite(HWND hwnd);

/* Scene object placement */
void PlaceObjectInScene(HWND hwnd, int objectIndex, int x, int y);
void RemoveSelectedSceneObject(HWND hwnd);

/* About */
void ShowAbout(HWND hwnd);

#endif
