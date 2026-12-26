
local APP_NAME = "Sao Visual"
local APP_VERSION = "1.0.0"
local PROJECT_EXTENSION = ".svproj"

local ffi = require("ffi")

ffi.cdef[[
typedef unsigned short WORD;
typedef unsigned long DWORD;
typedef int BOOL;
typedef void* HANDLE;
typedef void* HWND;
typedef void* HINSTANCE;
typedef void* LPVOID;
typedef const wchar_t* LPCWSTR;
typedef wchar_t* LPWSTR;
typedef long LONG;
typedef long long LPARAM;
typedef unsigned int UINT;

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
    LPCWSTR pidlRoot;
    LPWSTR pszDisplayName;
    LPCWSTR lpszTitle;
    UINT ulFlags;
    LPVOID lpfn;
    LPARAM lParam;
    int iImage;
} BROWSEINFOW;

int MultiByteToWideChar(
    unsigned int, DWORD, const char*, int,
    wchar_t*, int
);

int WideCharToMultiByte(
    unsigned int, DWORD, const wchar_t*, int,
    char*, int, const char*, BOOL*
);

BOOL GetOpenFileNameW(OPENFILENAMEW*);
LPVOID SHBrowseForFolderW(BROWSEINFOW*);
BOOL SHGetPathFromIDListW(LPVOID, LPWSTR);
void CoTaskMemFree(LPVOID);

BOOL CreateDirectoryW(LPCWSTR, LPVOID);
BOOL CopyFileW(LPCWSTR, LPCWSTR, BOOL);
BOOL DeleteFileW(LPCWSTR);
BOOL MoveFileW(LPCWSTR, LPCWSTR);
]]

local kernel32 = ffi.load("kernel32")
local comdlg32 = ffi.load("comdlg32")
local shell32 = ffi.load("shell32")
local ole32 = ffi.load("ole32")

local CP_UTF8 = 65001

local function toWide(value)
    value = tostring(value or "")
    local size = kernel32.MultiByteToWideChar(
        CP_UTF8, 0, value, -1, nil, 0
    )

    if size <= 0 then
        return nil
    end

    local buffer = ffi.new("wchar_t[?]", size)

    kernel32.MultiByteToWideChar(
        CP_UTF8, 0, value, -1, buffer, size
    )

    return buffer
end

local function toWideMulti(value)
    local length = #value

    local needed = kernel32.MultiByteToWideChar(
        65001, 0, value, length, nil, 0
    )

    local buffer = ffi.new("WCHAR[?]", needed + 2)

    kernel32.MultiByteToWideChar(
        65001, 0, value, length, buffer, needed
    )

    buffer[needed] = 0
    buffer[needed + 1] = 0

    return buffer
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

    local buffer = ffi.new("char[?]", size)

    kernel32.WideCharToMultiByte(
        CP_UTF8, 0, value, -1, buffer, size, nil, nil
    )

    return ffi.string(buffer)
end

local function normalizePath(path)
    return tostring(path or ""):gsub("/", "\\"):gsub("\\+$", "")
end

local function joinPath(a, b)
    return normalizePath(a) .. "\\" .. b
end

local function createDirectory(path)
    local wide = toWide(path)

    if not wide then
        return false
    end

    if kernel32.CreateDirectoryW(wide, nil) then
        return true
    end

    return love.filesystem.getInfo(path) ~= nil
        or os.rename(path, path) == true
end

local function makeDirectories(path)
    path = normalizePath(path)

    local current = ""

    if path:match("^%a:\\") then
        current = path:sub(1, 3)
        path = path:sub(4)
    elseif path:match("^\\\\") then
        local server, share, remainder =
            path:match("^\\\\([^\\]+)\\([^\\]+)\\?(.*)$")

        if not server then
            return false
        end

        current = "\\\\" .. server .. "\\" .. share
        path = remainder or ""
    else
        return false
    end

    for part in path:gmatch("[^\\]+") do
        current = joinPath(current, part)
        local wide = toWide(current)

        if not kernel32.CreateDirectoryW(wide, nil) then
            local attributes = love.filesystem.getInfo(current)

            if not attributes and not os.rename(current, current) then
                -- Existing Windows directories are accepted below.
                local test = io.open(current, "r")

                if test then
                    test:close()
                end
            end
        end
    end

    return true
end

local function selectFolder(title)
    local info = ffi.new("BROWSEINFOW")
    local display = ffi.new("wchar_t[1024]")

    info.hwndOwner = nil
    info.pidlRoot = nil
    info.pszDisplayName = display
    info.lpszTitle = toWide(title or "Select Folder")
    info.ulFlags = 0x0001 + 0x0040

    local result = shell32.SHBrowseForFolderW(info)

    if result == nil then
        return nil
    end

    local path = ffi.new("wchar_t[32768]")
    local success = shell32.SHGetPathFromIDListW(result, path)

    ole32.CoTaskMemFree(result)

    if not success then
        return nil
    end

    return normalizePath(fromWide(path))
end

local function selectFile(title, filter, initialDirectory)
    local filename = ffi.new("wchar_t[32768]")

    local filter = toWideMulti(
        "Sao Visual Project (*.svproj)\0*.svproj\0"
        .. "All Files (*.*)\0*.*\0"
    )

ofn.lpstrFilter = filter

    local filterWide = toWide(filter)
    local titleWide = toWide(title)
    local initialWide = initialDirectory
        and toWide(initialDirectory)
        or nil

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

local function copyFile(source, destination)
    local sourceWide = toWide(source)
    local destinationWide = toWide(destination)

    if not sourceWide or not destinationWide then
        return false
    end

    return kernel32.CopyFileW(
        sourceWide,
        destinationWide,
        true
    ) ~= 0
end

local function deleteFile(path)
    local wide = toWide(path)
    return wide and kernel32.DeleteFileW(wide) ~= 0
end

local function moveFile(source, destination)
    local sourceWide = toWide(source)
    local destinationWide = toWide(destination)

    if not sourceWide or not destinationWide then
        return false
    end

    return kernel32.MoveFileW(
        sourceWide,
        destinationWide
    ) ~= 0
end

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

local function setColor(c)
    love.graphics.setColor(c)
end

local function drawText(text, x, y, f, color)
    love.graphics.setFont(f or font)
    setColor(color or colors.text)
    love.graphics.print(tostring(text or ""), x, y)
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

local function drawButton(text, x, y, w, h, callback)
    drawPanel(x, y, w, h)

    love.graphics.setFont(font)
    local tw = font:getWidth(text)
    local th = font:getHeight()

    drawText(text, x + (w - tw) / 2, y + (h - th) / 2)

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

local function notify(message)
    notification = message
    notificationTimer = 3
end

local function sanitizeName(name)
    name = name:gsub("[^%w%-%_ ]", "")
    name = name:gsub("^%s+", ""):gsub("%s+$", "")
    name = name:gsub("%s+", "_")
    return name
end

local function encode(value)
    value = tostring(value or "")

    return (value:gsub(".", function(c)
        return string.format("%%%02X", string.byte(c))
    end))
end

local function decode(value)
    return (value:gsub("%%(%x%x)", function(hex)
        return string.char(tonumber(hex, 16))
    end))
end

local function serializeProject(p)
    local lines = {
        "SAO_VISUAL_PROJECT",
        "format_version=1",
        "name=" .. encode(p.name),
        "author=" .. encode(p.author),
        "description=" .. encode(p.description),
        "version=" .. encode(p.version),
        "project_path=" .. encode(p.path),
        "grid_width=" .. tostring(p.gridWidth),
        "grid_height=" .. tostring(p.gridHeight),
        "cell_size=20",
        "steps_per_second=" .. tostring(p.stepsPerSecond),
        "resolution_width=" .. tostring(p.gridWidth * 20),
        "resolution_height=" .. tostring(p.gridHeight * 20)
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

    local p = {
        name = decode(values.name or ""),
        author = decode(values.author or ""),
        description = decode(values.description or ""),
        version = decode(values.version or "1.0.0"),
        path = decode(values.project_path or ""),
        gridWidth = tonumber(values.grid_width) or 20,
        gridHeight = tonumber(values.grid_height) or 16,
        stepsPerSecond = tonumber(values.steps_per_second) or 10
    }

    if p.name == "" then
        return nil, "Project name is missing."
    end

    if p.gridWidth < 1 or p.gridHeight < 1 then
        return nil, "Invalid game resolution."
    end

    if p.stepsPerSecond < 1 or p.stepsPerSecond > 1000 then
        return nil, "Invalid game step rate."
    end

    return p
end

local function projectFile()
    return joinPath(project.path, "project" .. PROJECT_EXTENSION)
end

local function assetDirectory(category)
    return joinPath(
        joinPath(project.path, "assets"),
        categories[category].directory
    )
end

local function saveProject()
    if not project then
        return false
    end

    local file = io.open(projectFile(), "wb")

    if not file then
        notify("Could not write project file.")
        return false
    end

    file:write(serializeProject(project))
    file:close()

    notify("Project saved successfully.")
    return true
end

local function rememberProject(path)
    local file = love.filesystem.newFile("recent.txt")

    local existing = {}

    if file:open("r") then
        local data = file:read()
        file:close()

        for line in data:gmatch("[^\r\n]+") do
            existing[#existing + 1] = line
        end
    end

    local updated = {encode(path)}

    for _, item in ipairs(existing) do
        if item ~= updated[1] and #updated < 10 then
            updated[#updated + 1] = item
        end
    end

    love.filesystem.write("recent.txt", table.concat(updated, "\n"))
end

local function refreshProjects()
    projects = {}

    local file = love.filesystem.newFile("recent.txt")

    if not file:open("r") then
        return
    end

    local data = file:read()
    file:close()

    for line in data:gmatch("[^\r\n]+") do
        local path = decode(line)
        local projectFilePath = joinPath(path, "project" .. PROJECT_EXTENSION)

        local handle = io.open(projectFilePath, "rb")

        if handle then
            local content = handle:read("*a")
            handle:close()

            local p = parseProject(content)

            if p then
                p.path = path

                projects[#projects + 1] = p
            end
        end
    end
end

local function loadProjectFromFile(filePath)
    local handle = io.open(filePath, "rb")

    if not handle then
        notify("Could not open project file.")
        return false
    end

    local data = handle:read("*a")
    handle:close()

    local loaded, err = parseProject(data)

    if not loaded then
        notify(err)
        return false
    end

    loaded.path = normalizePath(
        filePath:match("^(.*)\\[^\\]+$") or ""
    )

    if loaded.path == "" then
        notify("Invalid project directory.")
        return false
    end

    project = loaded

    screen = "editor"
    modal = nil
    activeField = nil

    rememberProject(project.path)
    refreshAssets()

    notify("Project opened successfully.")
    return true
end

local function loadProject()
    local file = selectFile(
        "Open Sao Visual Project",
        "Sao Visual Projects\0*.svproj\0All Files\0*.*\0\0"
    )

    if file then
        loadProjectFromFile(file)
    end
end

local function createProject()
    local name = fields.name or ""
    local folder = sanitizeName(name)

    if folder == "" then
        notify("Enter a valid project name.")
        return
    end

    if #folder > 64 then
        notify("Project names must be 64 characters or fewer.")
        return
    end

    local parent = fields.directory or ""

    if parent == "" then
        notify("Select a project directory.")
        return
    end

    local path = joinPath(parent, folder)

    local existing = io.open(
        joinPath(path, "project" .. PROJECT_EXTENSION),
        "rb"
    )

    if existing then
        existing:close()
        notify("A project already exists in this directory.")
        return
    end

    local directories = {
        path,
        joinPath(path, "assets"),
        joinPath(path, "assets\\sprites"),
        joinPath(path, "assets\\backgrounds"),
        joinPath(path, "assets\\sounds"),
        joinPath(path, "scenes"),
        joinPath(path, "scripts"),
        joinPath(path, "data")
    }

    for _, directory in ipairs(directories) do
        local wide = toWide(directory)

        if not kernel32.CreateDirectoryW(wide, nil) then
            local test = io.open(directory, "r")

            if not test then
                notify("Could not create project directory.")
                return
            end

            test:close()
        end
    end

    project = {
        name = name,
        folder = folder,
        path = path,
        author = fields.author or "",
        description = fields.description or "",
        version = fields.version ~= "" and fields.version or "1.0.0",
        gridWidth = 20,
        gridHeight = 16,
        stepsPerSecond = 10
    }

    if not saveProject() then
        project = nil
        return
    end

    screen = "editor"
    modal = nil
    activeField = nil

    rememberProject(path)
    refreshProjects()
    refreshAssets()

    notify("New project created.")
end

local function openNewProject()
    fields = {
        name = "",
        author = "",
        description = "",
        version = "1.0.0",
        directory = ""
    }

    activeField = "name"
    modal = "new"
end

local function openProjectBrowser()
    refreshProjects()
    scroll = 0
    modal = "open"
end

function refreshAssets()
    assets = {}

    if not project then
        return
    end

    local directory = assetDirectory(assetCategory)

    local command = "dir"

    local files = love.filesystem.getDirectoryItems(
        "assets/" .. assetCategory
    )

    -- The external project directory is enumerated through Windows.
    -- FindFirstFileW is used below.

    ffi.cdef[[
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
        wchar_t cFileName[260];
        wchar_t cAlternateFileName[14];
    } WIN32_FIND_DATAW;

    HANDLE FindFirstFileW(LPCWSTR, WIN32_FIND_DATAW*);
    BOOL FindNextFileW(HANDLE, WIN32_FIND_DATAW*);
    BOOL FindClose(HANDLE);
    ]]

    local search = toWide(joinPath(directory, "*"))
    local data = ffi.new("WIN32_FIND_DATAW")

    local handle = kernel32.FindFirstFileW(search, data)

    if handle == ffi.cast("HANDLE", -1) then
        return
    end

    repeat
        local filename = fromWide(data.cFileName)

        if filename ~= "." and filename ~= ".." then
            local isDirectory =
                bit.band(tonumber(data.dwFileAttributes), 0x10) ~= 0

            if not isDirectory then
                assets[#assets + 1] = filename
            end
        end
    until not kernel32.FindNextFileW(handle, data)

    kernel32.FindClose(handle)

    table.sort(assets, function(a, b)
        return a:lower() < b:lower()
    end)

    selectedAsset = nil
    assetPreview = nil
    soundPreview = nil
end

local function importAsset()
    if not project then
        return
    end

    local category = categories[assetCategory]

    local file = selectFile(
        "Import " .. category.label,
        category.filter,
        project.path
    )

    if not file then
        return
    end

    local filename = file:match("([^\\]+)$")

    if not filename then
        notify("Invalid file name.")
        return
    end

    local extension = filename:match("%.([^%.]+)$")

    if not extension then
        notify("Unsupported file.")
        return
    end

    extension = extension:lower()

    local allowed = {
        png = true,
        bmp = true,
        gif = true,
        wav = true,
        mp3 = true,
        ogg = true
    }

    if not allowed[extension] then
        notify("Unsupported asset format.")
        return
    end

    if assetCategory == "sounds" then
        if extension ~= "wav"
        and extension ~= "mp3"
        and extension ~= "ogg" then
            notify("Sounds must be WAV, MP3, or OGG.")
            return
        end
    else
        if extension ~= "png"
        and extension ~= "bmp"
        and extension ~= "gif" then
            notify("Images must be PNG, BMP, or GIF.")
            return
        end
    end

    local destination = joinPath(
        assetDirectory(assetCategory),
        filename
    )

    if not copyFile(file, destination) then
        notify("Could not import asset.")
        return
    end

    refreshAssets()
    notify("Asset imported successfully.")
end

local function selectAsset(filename)
    selectedAsset = filename
    assetPreview = nil
    soundPreview = nil

    local path = joinPath(
        assetDirectory(assetCategory),
        filename
    )

    if assetCategory == "sounds" then
        local success, source = pcall(
            love.audio.newSource,
            path,
            "static"
        )

        if success then
            soundPreview = source
        end

        return
    end

    local extension = filename:match("%.([^%.]+)$")
    extension = extension and extension:lower() or ""

    if extension == "gif" then
        return
    end

    local success, image = pcall(
        love.graphics.newImage,
        path
    )

    if success then
        assetPreview = image
    end
end

local function renameAsset()
    if not selectedAsset then
        return
    end

    fields.rename = selectedAsset
    activeField = "rename"
    modal = "rename"
end

local function confirmRename()
    local newName = fields.rename or ""

    newName = newName:gsub("[/\\:*?\"<>|]", "")

    if newName == "" then
        notify("Enter a valid asset name.")
        return
    end

    if not newName:match("%.[%w]+$") then
        local extension = selectedAsset:match("%.[%w]+$")
        newName = newName .. (extension or "")
    end

    local oldPath = joinPath(
        assetDirectory(assetCategory),
        selectedAsset
    )

    local newPath = joinPath(
        assetDirectory(assetCategory),
        newName
    )

    if not moveFile(oldPath, newPath) then
        notify("Could not rename asset.")
        return
    end

    modal = nil
    activeField = nil

    refreshAssets()
    notify("Asset renamed.")
end

local function deleteAsset()
    if not selectedAsset then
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
    notify("Asset deleted.")
end

local function drawMenuBar()
    drawPanel(0, 0, love.graphics.getWidth(), 27)

    local menus = {
        {"File", 10},
        {"Edit", 65},
        {"View", 120},
        {"Help", 180}
    }

    for _, item in ipairs(menus) do
        drawText(item[1], item[2], 6, font)
    end
end

local function drawHome()
    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()

    drawMenuBar()

    drawPanel(0, 27, w, 42)

    drawButton("New Project", 10, 33, 110, 30, openNewProject)
    drawButton("Open Project", 128, 33, 110, 30, loadProject)

    drawText("Welcome to Sao Visual", 35, 115, titleFont, colors.blue)
    drawText("Visual game development powered by Lua.", 35, 155, font)

    drawPanel(35, 205, w - 70, h - 245)

    drawText("Recent Projects", 50, 220, titleFont)

    if #projects == 0 then
        drawText(
            "No projects found. Create your first project to get started.",
            55, 270, font
        )
    else
        for i, p in ipairs(projects) do
            local y = 265 + (i - 1) * 45

            if y > h - 70 then
                break
            end

            drawPanel(50, y, w - 100, 38, colors.panel)

            drawText(p.name, 62, y + 4, font)
            drawText("Version " .. p.version, 62, y + 20, smallFont)

            drawButton("Open", w - 145, y + 4, 75, 29, function()
                loadProjectFromFile(
                    joinPath(p.path, "project" .. PROJECT_EXTENSION)
                )
            end)
        end
    end
end

local function drawEditor()
    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()

    drawMenuBar()

    drawPanel(0, 27, w, 42)

    drawButton("Save", 10, 33, 75, 30, saveProject)

    drawButton("Assets", 92, 33, 85, 30, function()
        screen = "assets"
        refreshAssets()
    end)

    drawButton("Projects", 184, 33, 90, 30, function()
        screen = "home"
        project = nil
        refreshProjects()
    end)

    if not project then
        return
    end

    drawPanel(10, 85, w - 20, 90)

    drawText(project.name, 25, 95, titleFont, colors.blue)
    drawText("Author: " .. project.author, 25, 125, font)
    drawText("Version: " .. project.version, 25, 147, font)

    drawPanel(10, 190, w - 20, h - 250)

    drawText("Project Properties", 25, 205, titleFont)

    drawText("Project Directory", 30, 245, font)
    drawText(project.path, 30, 270, smallFont)

    drawText("Game Resolution", 30, 305, font)

    drawText(
        project.gridWidth .. " × " .. project.gridHeight
        .. " cells (" .. project.gridWidth * 20
        .. " × " .. project.gridHeight * 20 .. " pixels)",
        30, 330, font
    )

    drawText("Grid cell size: 20 × 20 pixels", 30, 360, font)

    drawText(
        "Game steps per second: " .. project.stepsPerSecond,
        30, 390, font
    )

    drawText("Game Description", 30, 425, font)
    drawText(project.description, 30, 450, smallFont)

    drawText("Sao Visual v" .. APP_VERSION, 15, h - 35, smallFont)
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

        if assetCategory == item[1] then
            drawPanel(20, y, 155, 35, colors.selected)
        else
            drawPanel(20, y, 155, 35)
        end

        drawText(item[2], 32, y + 9, font)

        buttons[#buttons + 1] = {
            x = 20,
            y = y,
            w = 155,
            h = 35,
            callback = function()
                assetCategory = item[1]
                refreshAssets()
            end
        }
    end

    drawPanel(195, 85, 280, h - 105)
    drawText(categories[assetCategory].label, 208, 98, titleFont)

    local visible = math.floor((h - 165) / 35)

    for i = 1, math.min(#assets, visible) do
        local filename = assets[i]
        local y = 135 + (i - 1) * 35

        if selectedAsset == filename then
            drawPanel(205, y, 260, 30, colors.selected)
        else
            drawPanel(205, y, 260, 30)
        end

        drawText(filename, 215, y + 7, smallFont)

        buttons[#buttons + 1] = {
            x = 205,
            y = y,
            w = 260,
            h = 30,
            callback = function()
                selectAsset(filename)
            end
        }
    end

    drawPanel(485, 85, w - 495, h - 105)
    drawText("Asset Preview", 500, 98, titleFont)

    if selectedAsset then
        drawText(selectedAsset, 500, 135, font)

        if assetCategory == "sounds" then
            drawText("Audio file", 500, 175, font)

            if soundPreview then
                drawButton("Play", 500, 210, 80, 30, function()
                    soundPreview:stop()
                    soundPreview:play()
                end)

                drawButton("Stop", 590, 210, 80, 30, function()
                    soundPreview:stop()
                end)
            else
                drawText("This audio file could not be loaded.", 500, 210, smallFont)
            end

        elseif assetPreview then
            local imageWidth = assetPreview:getWidth()
            local imageHeight = assetPreview:getHeight()

            drawText(
                imageWidth .. " × " .. imageHeight .. " pixels",
                500, 165, smallFont
            )

            local maxWidth = w - 535
            local maxHeight = h - 250

            local scale = math.min(
                maxWidth / imageWidth,
                maxHeight / imageHeight,
                1
            )

            local drawWidth = imageWidth * scale
            local drawHeight = imageHeight * scale

            setColor(colors.white)

            love.graphics.draw(
                assetPreview,
                500 + (maxWidth - drawWidth) / 2,
                205 + (maxHeight - drawHeight) / 2,
                0,
                scale,
                scale
            )

        else
            local extension = selectedAsset:match("%.([^%.]+)$")
            extension = extension and extension:lower() or ""

            if extension == "gif" then
                drawText("GIF imported successfully.", 500, 175, font)
                drawText(
                    "GIF preview is not supported by the current LÖVE image loader.",
                    500, 200, smallFont
                )
            else
                drawText("Unable to preview this image.", 500, 175, font)
            end
        end
    else
        drawText("Select an asset to preview it.", 500, 145, font)
    end
end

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

    buttons[#buttons + 1] = {
        x = x + 25,
        y = y + 325,
        w = 330,
        h = 30,
        callback = function()
            activeField = nil
        end
    }

    drawButton("Browse", x + 365, y + 325, 110, 30, function()
        local folder = selectFolder("Choose Project Parent Directory")

        if folder then
            fields.directory = folder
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

    drawText("Select a recent project or browse for one:", x + 20, y + 50, font)

    local visible = 6

    for i = 1, visible do
        local index = i + scroll
        local p = projects[index]

        if p then
            local py = y + 85 + (i - 1) * 42

            drawPanel(x + 20, py, mw - 40, 36)

            drawText(p.name, x + 30, py + 3, font)
            drawText(p.path, x + 30, py + 20, smallFont)

            drawButton("Open", x + mw - 105, py + 4, 70, 28, function()
                loadProjectFromFile(
                    joinPath(p.path, "project" .. PROJECT_EXTENSION)
                )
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

    local width = font:getWidth(notification) + 30

    drawPanel(w - width - 15, h - 55, width, 35)
    drawText(notification, w - width, h - 47, font)
end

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
        notificationTimer = notificationTimer - dt
    end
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

        if x >= b.x and x <= b.x + b.w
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

function love.keypressed(key)
    if key == "escape" then
        if modal then
            modal = nil
            activeField = nil
        elseif screen == "assets" then
            screen = "editor"
        end

        return
    end

    if activeField then
        if key == "backspace" then
            local value = fields[activeField] or ""

            if #value > 0 then
                local byteoffset = #value

                while byteoffset > 1 do
                    local byte = value:byte(byteoffset)

                    if byte < 128 or byte >= 192 then
                        break
                    end

                    byteoffset = byteoffset - 1
                end

                fields[activeField] = value:sub(1, byteoffset - 1)
            end

        elseif key == "tab" then
            local order = {
                "name",
                "author",
                "description",
                "version"
            }

            for i, name in ipairs(order) do
                if name == activeField then
                    activeField = order[i % #order + 1]
                    break
                end
            end

        elseif key == "return" then
            if modal == "new" then
                createProject()
            elseif modal == "rename" then
                confirmRename()
            end
        end

        return
    end

    if key == "s" and love.keyboard.isDown("lctrl", "rctrl") then
        saveProject()
    end

    if key == "n" and love.keyboard.isDown("lctrl", "rctrl") then
        openNewProject()
    end

    if key == "o" and love.keyboard.isDown("lctrl", "rctrl") then
        loadProject()
    end
end

function love.quit()
    if project then
        saveProject()
    end
end
