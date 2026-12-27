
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

/* Asset limits */
#define MAX_ASSETS 256

/* Asset information */
struct AssetEntry
{
    char type[24];
    char name[MAX_PATH];
    char relativePath[MAX_PATH];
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

/* About */
void ShowAbout(HWND hwnd);

#endif
