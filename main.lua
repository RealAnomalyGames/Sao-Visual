local APP_NAME = "Sao Visual"
local APP_VERSION = "1.0.0"
local PROJECT_EXTENSION = ".svproj"

local ffi = require("ffi")

-- =========================================================
-- WINDOWS API
-- =========================================================

ffi.cdef[[
typedef unsigned short WCHAR;
typedef unsigned short WORD;
typedef unsigned long DWORD;
typedef int BOOL;
typedef void* HANDLE;
typedef void* HWND;
typedef void* HINSTANCE;
typedef void* LPVOID;
typedef const WCHAR* LPCWSTR;
typedef WCHAR* LPWSTR;
typedef long long LPARAM;
typedef unsigned int UINT;
typedef unsigned long ULONG_PTR;

typedef struct {
    DWORD lStructSize;
    HWND hwndOwner;
    HINSTANCE hInstance;
    LPCWSTR lpstrFilter;
    LPWSTR lpstrCustomFilter;
    DWORD nMaxCustFilter;
    DWORD nFilterIndex;
    LPWSTR lpstrFile;
    DWORD nMaxFile;
    LPWSTR lpstrFileTitle;
    DWORD nMaxFileTitle;
    LPCWSTR lpstrInitialDir;
    LPCWSTR lpstrTitle;
    DWORD Flags;
    WORD nFileOffset;
    WORD nFileExtension;
    LPCWSTR lpstrDefExt;
    LPARAM lCustData;
    LPVOID lpfnHook;
    LPCWSTR lpTemplateName;
} OPENFILENAMEW;

typedef struct {
    HWND hwndOwner;
    LPVOID pidlRoot;
    LPWSTR pszDisplayName;
    LPCWSTR lpszTitle;
    UINT ulFlags;
    LPVOID lpfn;
    LPARAM lParam;
    int iImage;
} BROWSEINFOW;

typedef struct {
    DWORD dwFileAttributes;
    DWORD ftCreationTimeLow;
    DWORD ftCreationTimeHigh;
    DWORD ftLastAccessTimeLow;
    DWORD ftLastAccessTimeHigh;
    DWORD ftLastWriteTimeLow;
    DWORD ftLastWriteTimeHigh;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    WCHAR cFileName[260];
    WCHAR cAlternateFileName[14];
} WIN32_FIND_DATAW;

int MultiByteToWideChar(UINT, DWORD, const char*, int, WCHAR*, int);
int WideCharToMultiByte(UINT, DWORD, const WCHAR*, int, char*, int, const char*, BOOL*);

BOOL GetOpenFileNameW(OPENFILENAMEW*);
LPVOID SHBrowseForFolderW(BROWSEINFOW*);
BOOL SHGetPathFromIDListW(LPVOID, LPWSTR);
void CoTaskMemFree(LPVOID);

BOOL CreateDirectoryW(LPCWSTR, LPVOID);
BOOL CopyFileW(LPCWSTR, LPCWSTR, BOOL);
BOOL DeleteFileW(LPCWSTR);
BOOL MoveFileW(LPCWSTR, LPCWSTR);
DWORD GetFileAttributesW(LPCWSTR);

HANDLE FindFirstFileW(LPCWSTR, WIN32_FIND_DATAW*);
BOOL FindNextFileW(HANDLE, WIN32_FIND_DATAW*);
BOOL FindClose(HANDLE);

HANDLE CreateFileW(
    LPCWSTR, DWORD, DWORD, LPVOID, DWORD, DWORD, HANDLE
);
BOOL ReadFile(HANDLE, LPVOID, DWORD, DWORD*, LPVOID);
BOOL WriteFile(HANDLE, const void*, DWORD, DWORD*, LPVOID);
BOOL CloseHandle(HANDLE);
DWORD GetFileSize(HANDLE, DWORD*);
DWORD GetLastError(void);
]]

local kernel32 = ffi.load("kernel32")
local comdlg32 = ffi.load("comdlg32")
local shell32 = ffi.load("shell32")
local ole32 = ffi.load("ole32")

local CP_UTF8 = 65001
local INVALID_HANDLE = ffi.cast("HANDLE", -1)
local INVALID_ATTRIBUTES = 0xFFFFFFFF

local GENERIC_READ = 0x80000000
local GENERIC_WRITE = 0x40000000
local FILE_SHARE_READ = 1
local OPEN_EXISTING = 3
local CREATE_NEW = 1
local CREATE_ALWAYS = 2
local FILE_ATTRIBUTE_NORMAL = 0x80
local FILE_ATTRIBUTE_DIRECTORY = 0x10

local function toWide(value)
    value = tostring(value or "")

    local size = kernel32.MultiByteToWideChar(
        CP_UTF8, 0, value, -1, nil, 0
    )

    if size <= 0 then
        return nil
    end

    local result = ffi.new("WCHAR[?]", size)

    if kernel32.MultiByteToWideChar(
        CP_UTF8, 0, value, -1, result, size
    ) <= 0 then
        return nil
    end

    return result
end

local function toWideMulti(value)
    local size = kernel32.MultiByteToWideChar(
        CP_UTF8, 0, value, #value, nil, 0
    )

    if size <= 0 then
        return nil
    end

    local result = ffi.new("WCHAR[?]", size + 2)

    kernel32.MultiByteToWideChar(
        CP_UTF8, 0, value, #value, result, size
    )

    result[size] = 0
    result[size + 1] = 0

    return result
end

local function fromWide(value)
    if value == nil then
        return ""
    end

    local size = kernel32.WideCharToMultiByte(
        CP_UTF8, 0, value, -1, nil, 0, nil, nil
    )

    if size <= 0 then
        return ""
    end

    local result = ffi.new("char[?]", size)

    kernel32.WideCharToMultiByte(
        CP_UTF8, 0, value, -1, result, size, nil, nil
    )

    return ffi.string(result)
end

local function normalizePath(path)
    path = tostring(path or ""):gsub("/", "\\")

    if path:match("^%a:\\+$") then
        return path:sub(1, 3)
    end

    return path:gsub("\\+$", "")
end

local function joinPath(a, b)
    local base = normalizePath(a)

    if base:sub(-1) == "\\" then
        return base .. b
    end

    return base .. "\\" .. b
end

local function getAttributes(path)
    local wide = toWide(path)

    if not wide then
        return nil
    end

    local result = kernel32.GetFileAttributesW(wide)

    if result == INVALID_ATTRIBUTES then
        return nil
    end

    return tonumber(result)
end

local function pathExists(path)
    return getAttributes(path) ~= nil
end

local function directoryExists(path)
    local attributes = getAttributes(path)

    return attributes ~= nil
        and bit.band(attributes, FILE_ATTRIBUTE_DIRECTORY) ~= 0
end

local function makeDirectory(path)
    local wide = toWide(path)

    if not wide then
        return false
    end

    if kernel32.CreateDirectoryW(wide, nil) then
        return true
    end

    return directoryExists(path)
end

local function readFile(path)
    local wide = toWide(path)

    if not wide then
        return nil, "Invalid file path."
    end

    local handle = kernel32.CreateFileW(
        wide,
        GENERIC_READ,
        FILE_SHARE_READ,
        nil,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nil
    )

    if handle == INVALID_HANDLE then
        return nil, "Could not open file. Windows error: "
            .. tostring(kernel32.GetLastError())
    end

    local sizeHigh = ffi.new("DWORD[1]")
    local sizeLow = kernel32.GetFileSize(handle, sizeHigh)

    if sizeLow == 0xFFFFFFFF and kernel32.GetLastError() ~= 0 then
        kernel32.CloseHandle(handle)
        return nil, "Could not determine file size."
    end

    local size = tonumber(sizeLow)
        + tonumber(sizeHigh[0]) * 4294967296

    if size > 64 * 1024 * 1024 then
        kernel32.CloseHandle(handle)
        return nil, "Project file is unexpectedly large."
    end

    local buffer = ffi.new("uint8_t[?]", math.max(size, 1))
    local bytesRead = ffi.new("DWORD[1]")

    local success = kernel32.ReadFile(
        handle,
        buffer,
        size,
        bytesRead,
        nil
    )

    kernel32.CloseHandle(handle)

    if not success then
        return nil, "Could not read file."
    end

    return ffi.string(buffer, tonumber(bytesRead[0]))
end

local function writeFile(path, content)
    local wide = toWide(path)

    if not wide then
        return false, "Invalid file path."
    end

    local handle = kernel32.CreateFileW(
        wide,
        GENERIC_WRITE,
        0,
        nil,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nil
    )

    if handle == INVALID_HANDLE then
        return false, "Could not create file. Windows error: "
            .. tostring(kernel32.GetLastError())
    end

    local bytesWritten = ffi.new("DWORD[1]")
    local success = kernel32.WriteFile(
        handle,
        content,
        #content,
        bytesWritten,
        nil
    )

    kernel32.CloseHandle(handle)

    if not success or tonumber(bytesWritten[0]) ~= #content then
        return false, "Could not completely write the file."
    end

    return true
end

local function copyFile(source, destination)
    local a = toWide(source)
    local b = toWide(destination)

    return a ~= nil and b ~= nil
        and kernel32.CopyFileW(a, b, true) ~= 0
end

local function deleteFile(path)
    local wide = toWide(path)
    return wide ~= nil and kernel32.DeleteFileW(wide) ~= 0
end

local function moveFile(source, destination)
    local a = toWide(source)
    local b = toWide(destination)

    return a ~= nil and b ~= nil
        and kernel32.MoveFileW(a, b) ~= 0
end

local function listDirectory(path)
    local results = {}
    local search = toWide(joinPath(path, "*"))

    if not search then
        return results, "Invalid directory path."
    end

    local data = ffi.new("WIN32_FIND_DATAW")
    local handle = kernel32.FindFirstFileW(search, data)

    if handle == INVALID_HANDLE then
        local errorCode = tonumber(kernel32.GetLastError())

        if errorCode == 2 or errorCode == 3 then
            return results
        end

        return results, "Could not enumerate directory. Windows error: "
            .. tostring(errorCode)
    end

    while true do
        local name = fromWide(data.cFileName)

        if name ~= "." and name ~= ".." then
            local attributes = tonumber(data.dwFileAttributes)

            results[#results + 1] = {
                name = name,
                isDirectory = bit.band(
                    attributes,
                    FILE_ATTRIBUTE_DIRECTORY
                ) ~= 0
            }
        end

        if not kernel32.FindNextFileW(handle, data) then
            break
        end
    end

    kernel32.FindClose(handle)

    return results
end
-- =========================================================
-- WINDOWS FILE AND FOLDER DIALOGS
-- =========================================================

local function selectFolder(title)
    local info = ffi.new("BROWSEINFOW")
    local display = ffi.new("WCHAR[1024]")
    local titleWide = toWide(title or "Select Folder")

    info.hwndOwner = nil
    info.pidlRoot = nil
    info.pszDisplayName = display
    info.lpszTitle = titleWide
    info.ulFlags = 0x0001 + 0x0040

    local result = shell32.SHBrowseForFolderW(info)

    if result == nil then
        return nil
    end

    local path = ffi.new("WCHAR[32768]")
    local success = shell32.SHGetPathFromIDListW(result, path)

    ole32.CoTaskMemFree(result)

    if not success then
        return nil
    end

    return normalizePath(fromWide(path))
end

local function selectFile(title, filter, initialDirectory)
    local filename = ffi.new("WCHAR[32768]")
    local filterWide = toWideMulti(filter)
    local titleWide = toWide(title)

    local initialWide = initialDirectory
        and toWide(initialDirectory)
        or nil

    if not filterWide or not titleWide then
        return nil
    end

    local dialog = ffi.new("OPENFILENAMEW")

    dialog.lStructSize = ffi.sizeof("OPENFILENAMEW")
    dialog.hwndOwner = nil
    dialog.hInstance = nil
    dialog.lpstrFilter = filterWide
    dialog.lpstrCustomFilter = nil
    dialog.nMaxCustFilter = 0
    dialog.nFilterIndex = 1
    dialog.lpstrFile = filename
    dialog.nMaxFile = 32768
    dialog.lpstrFileTitle = nil
    dialog.nMaxFileTitle = 0
    dialog.lpstrInitialDir = initialWide
    dialog.lpstrTitle = titleWide
    dialog.Flags = 0x00001000 + 0x00000800 + 0x00080000
    dialog.nFileOffset = 0
    dialog.nFileExtension = 0
    dialog.lpstrDefExt = nil
    dialog.lCustData = 0
    dialog.lpfnHook = nil
    dialog.lpTemplateName = nil

    if not comdlg32.GetOpenFileNameW(dialog) then
        return nil
    end

    return normalizePath(fromWide(filename))
end

-- =========================================================
-- APPLICATION STATE
-- =========================================================

local screen = "home"
local project = nil
local projects = {}

local font
local smallFont
local titleFont

local buttons = {}
local fields = {}
local activeField = nil
local modal = nil

local notification = ""
local notificationTimer = 0
local scroll = 0

local assetCategory = "sprites"
local assets = {}
local selectedAsset = nil
local assetPreview = nil
local soundPreview = nil
local assetEnumeration = nil
local propertyResolutionMode = "basic"

local assetScroll = 0

local colors = {
    background = {0.72, 0.72, 0.72},
    panel = {0.82, 0.82, 0.82},
    light = {1, 1, 1},
    dark = {0.25, 0.25, 0.25},
    shadow = {0.45, 0.45, 0.45},
    blue = {0, 0, 0.50},
    white = {1, 1, 1},
    black = {0, 0, 0},
    text = {0.05, 0.05, 0.05},
    input = {1, 1, 1},
    selected = {0.65, 0.75, 0.90}
}

local categories = {
    sprites = {
        label = "Sprites",
        directory = "sprites",
        filter = "Image Files\0*.png;*.bmp;*.gif\0PNG Images\0*.png\0Bitmap Images\0*.bmp\0GIF Images\0*.gif\0All Files\0*.*\0\0"
    },

    backgrounds = {
        label = "Backgrounds",
        directory = "backgrounds",
        filter = "Image Files\0*.png;*.bmp;*.gif\0PNG Images\0*.png\0Bitmap Images\0*.bmp\0GIF Images\0*.gif\0All Files\0*.*\0\0"
    },

    sounds = {
        label = "Sounds",
        directory = "sounds",
        filter = "Audio Files\0*.wav;*.mp3;*.ogg\0WAV Files\0*.wav\0MP3 Files\0*.mp3\0OGG Files\0*.ogg\0All Files\0*.*\0\0"
    }
}

local function notify(message)
    notification = tostring(message or "")
    notificationTimer = 4
end

local function setColor(color)
    love.graphics.setColor(color)
end

local function drawText(value, x, y, selectedFont, color)
    love.graphics.setFont(selectedFont or font)
    setColor(color or colors.text)
    love.graphics.print(tostring(value or ""), x, y)
end

local function drawPanel(x, y, w, h, color)
    setColor(colors.shadow)
    love.graphics.rectangle("fill", x + 2, y + 2, w, h)

    setColor(color or colors.panel)
    love.graphics.rectangle("fill", x, y, w, h)

    setColor(colors.light)
    love.graphics.line(x, y, x + w, y)
    love.graphics.line(x, y, x, y + h)

    setColor(colors.dark)
    love.graphics.line(x, y + h, x + w, y + h)
    love.graphics.line(x + w, y, x + w, y + h)
end

local function drawButton(label, x, y, w, h, callback)
    drawPanel(x, y, w, h)

    love.graphics.setFont(font)

    drawText(
        label,
        x + (w - font:getWidth(label)) / 2,
        y + (h - font:getHeight()) / 2
    )

    buttons[#buttons + 1] = {
        x = x,
        y = y,
        w = w,
        h = h,
        callback = callback
    }
end

local function drawField(label, key, x, y, w, h)
    drawText(label, x, y - 20, smallFont)
    drawPanel(x, y, w, h, colors.input)

    local value = fields[key] or ""

    love.graphics.setScissor(x + 5, y + 3, w - 10, h - 6)
    drawText(value, x + 6, y + 5)

    if activeField == key then
        local cursorX = x + 6 + font:getWidth(value)
        setColor(colors.black)
        love.graphics.line(cursorX, y + 5, cursorX, y + h - 5)
    end

    love.graphics.setScissor()

    buttons[#buttons + 1] = {
        x = x,
        y = y,
        w = w,
        h = h,
        callback = function()
            activeField = key
        end
    }
end

local function sanitizeName(name)
    name = name:gsub("[^%w%-%_ ]", "")
    name = name:gsub("^%s+", ""):gsub("%s+$", "")
    name = name:gsub("%s+", "_")
    return name
end

local function encode(value)
    value = tostring(value or "")
    local result = {}

    for i = 1, #value do
        result[#result + 1] = string.format("%%%02X", value:byte(i))
    end

    return table.concat(result)
end

local function decode(value)
    return (tostring(value or ""):gsub("%%(%x%x)", function(hex)
        return string.char(tonumber(hex, 16))
    end))
end

-- =========================================================
-- PROJECT FILE FORMAT
-- =========================================================

local function serializeProject(p)
    local cellSize = p.cellSize or 20

    local pixelWidth = p.pixelWidth
        or (p.gridWidth * cellSize)

    local pixelHeight = p.pixelHeight
        or (p.gridHeight * cellSize)

    local lines = {
        "SAO_VISUAL_PROJECT",
        "format_version=2",
        "name=" .. encode(p.name),
        "title=" .. encode(p.title or p.name),
        "author=" .. encode(p.author),
        "description=" .. encode(p.description),
        "version=" .. encode(p.version),
        "project_path=" .. encode(p.path),
        "resolution_mode=" .. tostring(p.resolutionMode or "basic"),
        "grid_width=" .. tostring(p.gridWidth),
        "grid_height=" .. tostring(p.gridHeight),
        "pixel_width=" .. tostring(pixelWidth),
        "pixel_height=" .. tostring(pixelHeight),
        "cell_size=" .. tostring(cellSize),
        "steps_per_second=" .. tostring(p.stepsPerSecond)
    }

    return table.concat(lines, "\n") .. "\n"
end

local function parseProject(data)
    if not data then
        return nil, "Unable to read project file."
    end

    local lines = {}

    for line in data:gmatch("[^\r\n]+") do
        lines[#lines + 1] = line
    end

    if lines[1] ~= "SAO_VISUAL_PROJECT" then
        return nil, "Invalid Sao Visual project file."
    end

    local values = {}

    for i = 2, #lines do
        local key, value = lines[i]:match("^([^=]+)=(.*)$")

        if key then
            values[key] = value
        end
    end

    local cellSize = tonumber(values.cell_size) or 20
    local gridWidth = tonumber(values.grid_width) or 20
    local gridHeight = tonumber(values.grid_height) or 16

    local p = {
        name = decode(values.name),
        title = decode(values.title or values.name),
        author = decode(values.author),
        description = decode(values.description),
        version = decode(values.version or "1.0.0"),
        path = decode(values.project_path),

        resolutionMode = values.resolution_mode == "advanced"
            and "advanced" or "basic",

        gridWidth = gridWidth,
        gridHeight = gridHeight,

        pixelWidth = tonumber(values.pixel_width)
            or (gridWidth * cellSize),

        pixelHeight = tonumber(values.pixel_height)
            or (gridHeight * cellSize),

        cellSize = cellSize,
        stepsPerSecond = tonumber(values.steps_per_second) or 10
    }

    if p.name == "" then
        return nil, "Project name is missing."
    end

    if p.title == "" then
        p.title = p.name
    end

    if p.gridWidth < 1 or p.gridHeight < 1
        or p.gridWidth > 819 or p.gridHeight > 819 then
        return nil, "Invalid game grid dimensions."
    end

    if p.pixelWidth < 1 or p.pixelHeight < 1
        or p.pixelWidth > 16384 or p.pixelHeight > 16384 then
        return nil, "Invalid game pixel resolution."
    end

    if p.stepsPerSecond < 1 or p.stepsPerSecond > 1000 then
        return nil, "Invalid game step rate."
    end

    if p.cellSize < 1 or p.cellSize > 256 then
        return nil, "Invalid grid cell size."
    end

    return p
end

local function projectFile(path)
    return joinPath(path, "project" .. PROJECT_EXTENSION)
end

local function assetDirectory(category)
    return joinPath(
        joinPath(project.path, "assets"),
        categories[category].directory
    )
end

local function saveProject(showNotification)
    if not project then
        return false
    end

    local success, err = writeFile(
        projectFile(project.path),
        serializeProject(project)
    )

    if not success then
        notify(err)
        return false
    end

    if showNotification ~= false then
        notify("Project saved successfully.")
    end

    return true
end

-- =========================================================
-- GAME 
-- =========================================================

local function openGameProperties()
    if not project then
        return
    end

    propertyResolutionMode = project.resolutionMode or "basic"

    fields = {
        gameTitle = project.title or project.name,
        gameAuthor = project.author or "",
        gameDescription = project.description or "",
        gameVersion = project.version or "1.0.0",

        gridWidth = tostring(project.gridWidth),
        gridHeight = tostring(project.gridHeight),

        pixelWidth = tostring(project.pixelWidth
            or project.gridWidth * project.cellSize),

        pixelHeight = tostring(project.pixelHeight
            or project.gridHeight * project.cellSize),

        stepsPerSecond = tostring(project.stepsPerSecond)
    }

    activeField = nil
    screen = "properties"
end

local function switchResolutionMode(mode)
    if mode == propertyResolutionMode then
        return
    end

    local cellSize = project.cellSize or 20

    if mode == "advanced" then
        local gridWidth = tonumber(fields.gridWidth)
            or project.gridWidth

        local gridHeight = tonumber(fields.gridHeight)
            or project.gridHeight

        fields.pixelWidth = tostring(gridWidth * cellSize)
        fields.pixelHeight = tostring(gridHeight * cellSize)

    elseif mode == "basic" then
        local pixelWidth = tonumber(fields.pixelWidth)
            or project.pixelWidth

        local pixelHeight = tonumber(fields.pixelHeight)
            or project.pixelHeight

        fields.gridWidth = tostring(
            math.max(1, math.floor(pixelWidth / cellSize + 0.5))
        )

        fields.gridHeight = tostring(
            math.max(1, math.floor(pixelHeight / cellSize + 0.5))
        )
    else
        return
    end

    propertyResolutionMode = mode
    activeField = nil
end

local function readPositiveInteger(value, minimum, maximum)
    value = tostring(value or "")

    if not value:match("^%d+$") then
        return nil
    end

    local number = tonumber(value)

    if not number or number < minimum or number > maximum then
        return nil
    end

    return number
end

local function applyGameProperties()
    if not project then
        return
    end

    local title = tostring(fields.gameTitle or "")
    title = title:gsub("^%s+", ""):gsub("%s+$", "")

    if title == "" then
        notify("Enter a game title.")
        return
    end

    local steps = readPositiveInteger(
        fields.stepsPerSecond, 1, 1000
    )

    if not steps then
        notify("Steps per second must be between 1 and 1000.")
        return
    end

    local cellSize = project.cellSize or 20

    local gridWidth
    local gridHeight
    local pixelWidth
    local pixelHeight

    if propertyResolutionMode == "basic" then
        gridWidth = readPositiveInteger(fields.gridWidth, 1, 819)
        gridHeight = readPositiveInteger(fields.gridHeight, 1, 819)

        if not gridWidth or not gridHeight then
            notify("Grid dimensions must be between 1 and 819.")
            return
        end

        pixelWidth = gridWidth * cellSize
        pixelHeight = gridHeight * cellSize

    else
        pixelWidth = readPositiveInteger(fields.pixelWidth, 1, 16384)
        pixelHeight = readPositiveInteger(fields.pixelHeight, 1, 16384)

        if not pixelWidth or not pixelHeight then
            notify("Pixel dimensions must be between 1 and 16384.")
            return
        end

        gridWidth = math.max(
            1, math.floor(pixelWidth / cellSize + 0.5)
        )

        gridHeight = math.max(
            1, math.floor(pixelHeight / cellSize + 0.5)
        )
    end

    project.title = title
    project.author = fields.gameAuthor or ""
    project.description = fields.gameDescription or ""
    project.version = fields.gameVersion or "1.0.0"

    project.resolutionMode = propertyResolutionMode

    project.gridWidth = gridWidth
    project.gridHeight = gridHeight

    project.pixelWidth = pixelWidth
    project.pixelHeight = pixelHeight

    project.stepsPerSecond = steps

    if saveProject(false) then
        activeField = nil
        screen = "editor"
        notify("Game  saved successfully.")
    end
end

-- =========================================================
-- RECENT PROJECTS
-- =========================================================

local function rememberProject(path)
    local existing = {}

    local data = love.filesystem.read("recent.txt")

    if data then
        for line in data:gmatch("[^\r\n]+") do
            existing[#existing + 1] = line
        end
    end

    local updated = {encode(path)}
    local current = updated[1]

    for _, item in ipairs(existing) do
        if item ~= current and #updated < 10 then
            updated[#updated + 1] = item
        end
    end

    love.filesystem.write(
        "recent.txt",
        table.concat(updated, "\n")
    )
end

local function refreshProjects()
    projects = {}

    local data = love.filesystem.read("recent.txt")

    if not data then
        return
    end

    for line in data:gmatch("[^\r\n]+") do
        local path = normalizePath(decode(line))
        local content = readFile(projectFile(path))

        if content then
            local p = parseProject(content)

            if p then
                p.path = path
                projects[#projects + 1] = p
            end
        end
    end
end

local assetNamesSeen = {}

-- =========================================================
-- PROJECT MANAGEMENT
-- =========================================================

local function createProject()
    local name = sanitizeName(fields.name or "")
    local parent = normalizePath(fields.directory or "")

    if name == "" then
        notify("Enter a valid project name.")
        return
    end

    if parent == "" or not directoryExists(parent) then
        notify("Choose a valid project parent directory.")
        return
    end

    local path = joinPath(parent, name)

    if pathExists(path) then
        notify("A folder with that project name already exists.")
        return
    end

    if not makeDirectory(path) then
        notify("Could not create project directory.")
        return
    end

    local folders = {
        joinPath(path, "assets"),
        joinPath(joinPath(path, "assets"), "sprites"),
        joinPath(joinPath(path, "assets"), "backgrounds"),
        joinPath(joinPath(path, "assets"), "sounds"),
        joinPath(path, "scenes"),
        joinPath(path, "scripts"),
        joinPath(path, "data")
    }

    for _, folder in ipairs(folders) do
        if not makeDirectory(folder) then
            notify("Could not create project folders.")
            return
        end
    end

    project = {
        name = name,
        title = name,
        author = fields.author or "",
        description = fields.description or "",
        version = fields.version ~= "" and fields.version or "1.0.0",
        path = path,

        resolutionMode = "basic",

        gridWidth = 20,
        gridHeight = 16,

        pixelWidth = 400,
        pixelHeight = 320,

        cellSize = 20,
        stepsPerSecond = 10
    }

    if not saveProject(false) then
        project = nil
        return
    end

    rememberProject(path)
    refreshProjects()

    modal = nil
    activeField = nil
    screen = "editor"

    notify("Project created successfully.")
end

local function loadProjectFromFile(path)
    local content, err = readFile(path)

    if not content then
        notify(err or "Could not open project file.")
        return false
    end

    local loaded, parseError = parseProject(content)

    if not loaded then
        notify(parseError or "Invalid project file.")
        return false
    end

    local normalizedFile = normalizePath(path)
    local parent = normalizedFile:match("^(.*)\\[^\\]+$")

    if not parent or not directoryExists(parent) then
        notify("Could not locate the project directory.")
        return false
    end

    loaded.path = normalizePath(parent)

    if not directoryExists(joinPath(loaded.path, "assets")) then
        notify("Project assets directory is missing.")
        return false
    end

    project = loaded

    rememberProject(project.path)
    refreshProjects()

    modal = nil
    activeField = nil
    screen = "editor"

    notify("Project opened successfully.")
    return true
end

local function loadProject()
    local path = selectFile(
        "Open Sao Visual Project",
        "Sao Visual Project\0*.svproj\0All Files\0*.*\0\0"
    )

    if path then
        loadProjectFromFile(path)
    end
end

-- =========================================================
-- ASSET MANAGEMENT
-- =========================================================

local function selectAsset(filename)
    if not project or not filename then
        return
    end

    selectedAsset = filename
    assetPreview = nil

    if soundPreview then
        soundPreview:stop()
        soundPreview = nil
    end

    local path = joinPath(assetDirectory(assetCategory), filename)
    local content, err = readFile(path)

    if not content then
        notify(err or "Could not read asset.")
        return
    end

    local fileData = love.filesystem.newFileData(content, filename)

    if assetCategory == "sounds" then
        local success, result = pcall(
            love.audio.newSource,
            fileData,
            "static"
        )

        if success then
            soundPreview = result
        else
            notify("Could not preview audio file.")
        end

    elseif not filename:lower():match("%.gif$") then
        local success, result = pcall(function()
            return love.graphics.newImage(fileData)
        end)

        if success then
            assetPreview = result
        else
            notify("Could not preview image.")
        end
    end
end

local function importAsset()
    if not project then
        return
    end

    local category = categories[assetCategory]

    local source = selectFile(
        "Import " .. category.label,
        category.filter
    )

    if not source then
        return
    end

    local filename = source:match("[^\\]+$")

    if not filename then
        notify("Invalid source filename.")
        return
    end

    local destination = joinPath(
        assetDirectory(assetCategory),
        filename
    )

    if pathExists(destination) then
        notify("An asset with that filename already exists.")
        return
    end

    if not copyFile(source, destination) then
        notify("Could not import asset.")
        return
    end

    refreshAssets()
    notify("Asset imported successfully.")
end

local function renameAsset()
    if not selectedAsset then
        notify("Select an asset first.")
        return
    end

    local name = selectedAsset:match("^(.*)%.[^%.]+$")

    fields.rename = name or selectedAsset
    activeField = "rename"
    modal = "rename"
end

local function confirmRename()
    if not selectedAsset then
        modal = nil
        return
    end

    local newName = sanitizeName(fields.rename or "")

    if newName == "" then
        notify("Enter a valid filename.")
        return
    end

    local extension = selectedAsset:match("(%.[^%.]+)$") or ""

    if newName:lower():sub(-#extension) ~= extension:lower() then
        newName = newName .. extension
    end

    local directory = assetDirectory(assetCategory)
    local oldPath = joinPath(directory, selectedAsset)
    local newPath = joinPath(directory, newName)

    if newName == selectedAsset then
        modal = nil
        activeField = nil
        return
    end

    if pathExists(newPath) then
        notify("An asset with that filename already exists.")
        return
    end

    if not moveFile(oldPath, newPath) then
        notify("Could not rename asset.")
        return
    end

    modal = nil
    activeField = nil

    refreshAssets()
    notify("Asset renamed successfully.")
end

local function deleteAsset()
    if not selectedAsset then
        notify("Select an asset first.")
        return
    end

    local path = joinPath(
        assetDirectory(assetCategory),
        selectedAsset
    )

    if not deleteFile(path) then
        notify("Could not delete asset.")
        return
    end

    refreshAssets()
    notify("Asset deleted successfully.")
end

-- =========================================================
-- ASSETS
-- =========================================================

local function closeAssetEnumeration()
    if assetEnumeration and assetEnumeration.handle then
        kernel32.FindClose(assetEnumeration.handle)
    end

    assetEnumeration = nil
end

local assetNamesSeen = {}

refreshAssets = function()
    closeAssetEnumeration()

    assets = {}
    assetNamesSeen = {}
    selectedAsset = nil
    assetPreview = nil
    assetScroll = 0

    if soundPreview then
        soundPreview:stop()
        soundPreview = nil
    end

    if not project then
        return
    end

    local directory = assetDirectory(assetCategory)
    local search = toWide(joinPath(directory, "*"))

    if not search then
        notify("Invalid asset directory.")
        return
    end

    local data = ffi.new("WIN32_FIND_DATAW")
    local handle = kernel32.FindFirstFileW(search, data)

    if handle == INVALID_HANDLE then
        local errorCode = tonumber(kernel32.GetLastError())

        if errorCode ~= 2 and errorCode ~= 3 then
            notify("Could not open asset directory. Windows error: "
                .. tostring(errorCode))
        end

        return
    end

    assetEnumeration = {
        handle = handle,
        data = data,
        finished = false
    }

    -- Process the first result immediately.
    local name = fromWide(data.cFileName)

    if name ~= "." and name ~= ".." then
        local attributes = tonumber(data.dwFileAttributes)
        local key = name:lower()

        if bit.band(attributes, FILE_ATTRIBUTE_DIRECTORY) == 0
            and not assetNamesSeen[key] then

            assetNamesSeen[key] = true
            assets[#assets + 1] = name
        end
    end
end

local function advanceAssetEnumeration()
    if not assetEnumeration then
        return
    end

    -- Limit work to 100 entries per frame.
    for i = 1, 100 do
        local success = kernel32.FindNextFileW(
            assetEnumeration.handle,
            assetEnumeration.data
        )

        if not success then
            closeAssetEnumeration()

            table.sort(assets, function(a, b)
                return a:lower() < b:lower()
            end)

            return
        end

        local name = fromWide(assetEnumeration.data.cFileName)

        if name ~= "." and name ~= ".." then
            local attributes = tonumber(assetEnumeration.data.dwFileAttributes)
            local key = name:lower()

            if bit.band(attributes, FILE_ATTRIBUTE_DIRECTORY) == 0
                and not assetNamesSeen[key] then

                assetNamesSeen[key] = true
                assets[#assets + 1] = name
            end
        end
    end
end

-- =========================================================
-- SCREENS
-- =========================================================

local function drawMenuBar()
    drawPanel(0, 0, love.graphics.getWidth(), 27)

    drawText("File", 10, 6)
    drawText("Edit", 65, 6)
    drawText("View", 120, 6)
    drawText("Help", 180, 6)
end

local function drawHome()
    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()

    drawMenuBar()
    drawPanel(0, 27, w, 42)

    drawButton("New Project", 10, 33, 110, 30, function()
        fields = {
            name = "",
            author = "",
            description = "",
            version = "1.0.0",
            directory = ""
        }

        activeField = "name"
        modal = "new"
    end)

    drawButton("Open Project", 128, 33, 110, 30, loadProject)

    drawText("Welcome to Sao Visual", 35, 115, titleFont, colors.blue)
    drawText("Visual game development powered by Lua.", 35, 155)

    drawPanel(35, 205, w - 70, h - 245)
    drawText("Recent Projects", 50, 220, titleFont)

    if #projects == 0 then
        drawText("No recent projects. Create a project to get started.", 55, 270)
    else
        for i, p in ipairs(projects) do
            local y = 265 + (i - 1) * 45

            if y > h - 70 then
                break
            end

            drawPanel(50, y, w - 100, 38)

            drawText(p.name, 62, y + 4)
            drawText("Version " .. p.version, 62, y + 20, smallFont)

            drawButton("Open", w - 145, y + 4, 75, 29, function()
                loadProjectFromFile(projectFile(p.path))
            end)
        end
    end
end

local function drawEditor()
    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()

    drawMenuBar()
    drawPanel(0, 27, w, 42)

    drawButton("Save", 10, 33, 75, 30, function()
        saveProject()
    end)

    drawButton("Assets", 92, 33, 85, 30, function()
        assetCategory = "sprites"
        refreshAssets()
        screen = "assets"
    end)

    drawButton("Projects", 184, 33, 90, 30, function()
        project = nil
        refreshProjects()
        screen = "home"
    end)

    drawButton("Game Properties", 282, 33, 145, 30, openGameProperties)

    if not project then
        return
    end

    drawPanel(10, 85, w - 20, 90)

    drawText(project.name, 25, 95, titleFont, colors.blue)
    drawText("Author: " .. project.author, 25, 125)
    drawText("Version: " .. project.version, 25, 147)

    drawPanel(10, 190, w - 20, h - 250)

    drawText("Project Properties", 25, 205, titleFont)
    drawText("Project Directory", 30, 245)
    drawText(project.path, 30, 270, smallFont)

    drawText("Game Resolution", 30, 305)

    if project.resolutionMode == "advanced" then
        drawText(
            project.pixelWidth .. " × " .. project.pixelHeight .. " pixels",
            30, 330
        )
    else
        drawText(
            project.gridWidth .. " × " .. project.gridHeight
                .. " cells (" .. project.pixelWidth
                .. " × " .. project.pixelHeight .. " pixels)",
            30, 330
        )
    end

    drawText(
        "Resolution Mode: "
            .. (project.resolutionMode == "advanced" and "Advanced" or "Basic"),
        30, 360
    )

    drawText(
        "Game steps per second: " .. project.stepsPerSecond,
        30, 390
    )

    drawText("Game Description", 30, 425)
    drawText(project.description, 30, 450, smallFont)

    drawText("Sao Visual v" .. APP_VERSION, 15, h - 35, smallFont)
end

local function drawGameProperties()
    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()

    drawMenuBar()
    drawPanel(0, 27, w, 42)

    drawText("Game Properties", 18, 85, titleFont, colors.blue)

    -- Resolution panel
    drawPanel(20, 120, 445, 350)
    drawText("Resolution", 35, 135, titleFont)

    drawButton("Basic", 40, 170, 130, 32, function()
        switchResolutionMode("basic")
    end)

    drawButton("Advanced", 180, 170, 130, 32, function()
        switchResolutionMode("advanced")
    end)

    if propertyResolutionMode == "basic" then
        drawText("Configure resolution using grid dimensions.", 40, 220, smallFont)

        drawField("Grid Width (cells)", "gridWidth", 40, 270, 175, 32)
        drawField("Grid Height (cells)", "gridHeight", 245, 270, 175, 32)

        local gw = tonumber(fields.gridWidth) or 0
        local gh = tonumber(fields.gridHeight) or 0

        drawText(
            "Pixel Resolution: "
                .. (gw * 20) .. " × " .. (gh * 20) .. " px",
            40, 335
        )

        drawText("Grid Cell Size: 20 × 20 pixels", 40, 370, smallFont)

    else
        drawText("Configure resolution using exact pixel dimensions.", 40, 220, smallFont)

        drawField("Width (pixels)", "pixelWidth", 40, 270, 175, 32)
        drawField("Height (pixels)", "pixelHeight", 245, 270, 175, 32)

        drawText("Grid Cell Size: 20 × 20 pixels", 40, 335, smallFont)
    end

    drawField(
        "Steps per Second",
        "stepsPerSecond",
        40, 410, 175, 32
    )

    -- Game information panel
    drawPanel(480, 120, w - 500, 350)
    drawText("Game Information", 495, 135, titleFont)

    drawField("Game Title", "gameTitle", 500, 195, w - 540, 32)
    drawField("Author", "gameAuthor", 500, 265, w - 540, 32)
    drawField("Version", "gameVersion", 500, 335, w - 540, 32)
    drawField("Description", "gameDescription", 500, 405, w - 540, 32)

    drawButton("Save Properties", w - 265, h - 65, 140, 35, applyGameProperties)

    drawButton("Cancel", w - 115, h - 65, 95, 35, function()
        activeField = nil
        screen = "editor"
    end)
end

local function makeAssetSelectionCallback(filename)
    local selectedFilename = filename

    return function()
        selectAsset(selectedFilename)
    end
end

local function drawAssets()
    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()

    drawMenuBar()
    drawPanel(0, 27, w, 42)

    drawButton("Back", 10, 33, 75, 30, function()
        screen = "editor"
    end)

    drawButton("Import", 92, 33, 85, 30, importAsset)
    drawButton("Rename", 184, 33, 85, 30, renameAsset)
    drawButton("Delete", 276, 33, 85, 30, deleteAsset)

    drawPanel(10, 85, 175, h - 105)
    drawText("Asset Categories", 22, 98, titleFont)

    local categoryNames = {
        {"sprites", "Sprites"},
        {"backgrounds", "Backgrounds"},
        {"sounds", "Sounds"}
    }

    for i, item in ipairs(categoryNames) do
        local y = 140 + (i - 1) * 45
        local categoryKey = item[1]

        drawPanel(
            20, y, 155, 35,
            assetCategory == categoryKey and colors.selected or colors.panel
        )

        drawText(item[2], 32, y + 9)

        buttons[#buttons + 1] = {
            x = 20,
            y = y,
            w = 155,
            h = 35,
            callback = function()
                assetCategory = categoryKey
                refreshAssets()
            end
        }
    end

    drawPanel(195, 85, 280, h - 105)
    drawText(categories[assetCategory].label, 208, 98, titleFont)

    local visible = math.max(1, math.floor((h - 165) / 35))

    for i = 1, visible do
        local index = i + assetScroll
        local filename = assets[index]

        if filename then
            local y = 135 + (i - 1) * 35

            drawPanel(
                205, y, 260, 30,
                selectedAsset == filename and colors.selected or colors.panel
            )

            drawText(filename, 215, y + 7, smallFont)

            buttons[#buttons + 1] = {
                x = 205,
                y = y,
                w = 260,
                h = 30,
                callback = makeAssetSelectionCallback(filename)
            }
        end
    end

    drawButton("Up", 205, h - 58, 70, 25, function()
        assetScroll = math.max(0, assetScroll - 1)
    end)

    drawButton("Down", 285, h - 58, 80, 25, function()
        assetScroll = math.min(
            math.max(0, #assets - visible),
            assetScroll + 1
        )
    end)

    drawPanel(485, 85, w - 495, h - 105)
    drawText("Asset Preview", 500, 98, titleFont)

    if selectedAsset then
        drawText(selectedAsset, 500, 135)

        if assetCategory == "sounds" then
            drawText("Audio file", 500, 175)

            if soundPreview then
                drawButton("Play", 500, 210, 80, 30, function()
                    soundPreview:stop()
                    soundPreview:play()
                end)

                drawButton("Stop", 590, 210, 80, 30, function()
                    soundPreview:stop()
                end)
            else
                drawText("Audio preview unavailable.", 500, 210, smallFont)
            end

        elseif assetPreview then
            local iw = assetPreview:getWidth()
            local ih = assetPreview:getHeight()

            drawText(iw .. " × " .. ih .. " pixels", 500, 165, smallFont)

            local maxWidth = math.max(1, w - 535)
            local maxHeight = math.max(1, h - 250)

            local scale = math.min(maxWidth / iw, maxHeight / ih, 1)
            local dw = iw * scale
            local dh = ih * scale

            setColor(colors.white)

            love.graphics.draw(
                assetPreview,
                500 + (maxWidth - dw) / 2,
                205 + (maxHeight - dh) / 2,
                0,
                scale,
                scale
            )

        else
            local extension = selectedAsset:match("%.([^%.]+)$")
            extension = extension and extension:lower() or ""

            if extension == "gif" then
                drawText("GIF imported successfully.", 500, 175)
                drawText("Animated GIF preview is not available.", 500, 200, smallFont)
            else
                drawText("Unable to preview this image.", 500, 175)
            end
        end
    else
        drawText("Select an asset to preview it.", 500, 145)
    end
end

-- =========================================================
-- DIALOGS
-- =========================================================

local function drawNewProjectModal()
    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()

    local mw, mh = 500, 445
    local x = (w - mw) / 2
    local y = (h - mh) / 2

    drawPanel(x, y, mw, mh)
    drawPanel(x, y, mw, 35, colors.blue)
    drawText("Create New Project", x + 12, y + 8, font, colors.white)

    drawField("Project Name", "name", x + 25, y + 75, 450, 30)
    drawField("Author", "author", x + 25, y + 135, 450, 30)
    drawField("Description", "description", x + 25, y + 195, 450, 30)
    drawField("Version", "version", x + 25, y + 255, 450, 30)

    drawText("Project Parent Directory", x + 25, y + 300, smallFont)

    drawPanel(x + 25, y + 325, 330, 30, colors.input)
    drawText(fields.directory or "", x + 31, y + 333, smallFont)

    drawButton("Browse", x + 365, y + 325, 110, 30, function()
        activeField = nil

        local selected = selectFolder("Choose Project Parent Directory")

        if selected then
            fields.directory = selected
        end
    end)

    drawButton("Create", x + 265, y + 390, 100, 32, createProject)

    drawButton("Cancel", x + 375, y + 390, 100, 32, function()
        modal = nil
        activeField = nil
    end)
end

local function drawOpenProjectModal()
    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()

    local mw, mh = 520, 430
    local x = (w - mw) / 2
    local y = (h - mh) / 2

    drawPanel(x, y, mw, mh)
    drawPanel(x, y, mw, 35, colors.blue)
    drawText("Recent Projects", x + 12, y + 8, font, colors.white)

    drawText("Select a recent project or browse for one:", x + 20, y + 50)

    local visible = 6

    for i = 1, visible do
        local p = projects[i + scroll]

        if p then
            local py = y + 85 + (i - 1) * 42

            drawPanel(x + 20, py, mw - 40, 36)
            drawText(p.name, x + 30, py + 3)
            drawText(p.path, x + 30, py + 20, smallFont)

            drawButton("Open", x + mw - 105, py + 4, 70, 28, function()
                loadProjectFromFile(projectFile(p.path))
            end)
        end
    end

    drawButton("Up", x + 20, y + 355, 65, 30, function()
        scroll = math.max(0, scroll - 1)
    end)

    drawButton("Down", x + 95, y + 355, 75, 30, function()
        scroll = math.min(math.max(0, #projects - visible), scroll + 1)
    end)

    drawButton("Browse...", x + 185, y + 355, 105, 30, loadProject)

    drawButton("Close", x + mw - 105, y + 355, 80, 30, function()
        modal = nil
    end)
end

local function drawRenameModal()
    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()

    local mw, mh = 430, 180
    local x = (w - mw) / 2
    local y = (h - mh) / 2

    drawPanel(x, y, mw, mh)
    drawPanel(x, y, mw, 35, colors.blue)
    drawText("Rename Asset", x + 12, y + 8, font, colors.white)

    drawField("New Asset Name", "rename", x + 20, y + 75, 390, 30)

    drawButton("Rename", x + 200, y + 125, 95, 32, confirmRename)

    drawButton("Cancel", x + 305, y + 125, 105, 32, function()
        modal = nil
        activeField = nil
    end)
end

local function drawNotification()
    if notificationTimer <= 0 then
        return
    end

    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()
    local width = math.min(font:getWidth(notification) + 30, w - 30)

    drawPanel(w - width - 15, h - 55, width, 35)
    drawText(notification, w - width, h - 47, font)
end

-- =========================================================
-- LOVE CALLBACKS
-- =========================================================

function love.load()
    love.graphics.setDefaultFilter("nearest", "nearest")

    font = love.graphics.newFont(13)
    smallFont = love.graphics.newFont(11)
    titleFont = love.graphics.newFont(19)

    love.window.setTitle(APP_NAME .. " v" .. APP_VERSION)

    refreshProjects()
end

function love.update(dt)
    if notificationTimer > 0 then
        notificationTimer = math.max(0, notificationTimer - dt)
    end

    advanceAssetEnumeration()
end

function love.draw()
    buttons = {}

    setColor(colors.background)

    love.graphics.rectangle(
        "fill",
        0,
        0,
        love.graphics.getWidth(),
        love.graphics.getHeight()
    )

    if screen == "home" then
        drawHome()
    elseif screen == "editor" then
        drawEditor()
    elseif screen == "assets" then
        drawAssets()
    elseif screen == "properties" then
        drawGameProperties()
    end

    if modal == "new" then
        drawNewProjectModal()
    elseif modal == "open" then
        drawOpenProjectModal()
    elseif modal == "rename" then
        drawRenameModal()
    end

    drawNotification()
end

function love.mousepressed(x, y, button)
    if button ~= 1 then
        return
    end

    for i = #buttons, 1, -1 do
        local b = buttons[i]

        if b.callback
        and x >= b.x and x <= b.x + b.w
        and y >= b.y and y <= b.y + b.h then
            b.callback()
            return
        end
    end

    activeField = nil
end

function love.textinput(text)
    if not activeField then
        return
    end

    fields[activeField] = (fields[activeField] or "") .. text
end

local function removeLastUTF8Character(value)
    if #value == 0 then
        return value
    end

    local position = #value

    while position > 1 do
        local byte = value:byte(position)

        if byte < 128 or byte >= 192 then
            break
        end

        position = position - 1
    end

    return value:sub(1, position - 1)
end

function love.keypressed(key)
    if key == "escape" then
        if modal then
            modal = nil
            activeField = nil
        elseif screen == "assets" then
            screen = "editor"
        elseif screen == "properties" then
            activeField = nil
            screen = "editor"
        end

        return
    end

    if activeField then
        if key == "backspace" then
            fields[activeField] = removeLastUTF8Character(
                fields[activeField] or ""
            )

        elseif key == "return" then
            if modal == "new" then
                createProject()
            elseif modal == "rename" then
                confirmRename()
            elseif screen == "properties" then
                applyGameProperties()
            end
        end

        return
    end

    if key == "s" and love.keyboard.isDown("lctrl", "rctrl") then
        saveProject()
    elseif key == "n" and love.keyboard.isDown("lctrl", "rctrl") then
        fields = {
            name = "",
            author = "",
            description = "",
            version = "1.0.0",
            directory = ""
        }

        activeField = "name"
        modal = "new"
    elseif key == "o" and love.keyboard.isDown("lctrl", "rctrl") then
        loadProject()
    end
end

function love.quit()
    closeAssetEnumeration()

    if soundPreview then
        soundPreview:stop()
    end

    if project then
        saveProject(false)
    end
end
