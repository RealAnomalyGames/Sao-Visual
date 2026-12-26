local APP_NAME = "Sao Visual"
local APP_VERSION = "1.0.0"
local PROJECT_EXTENSION = ".svproj"

local screen = "home"
local project = nil
local projects = {}

local font
local smallFont
local titleFont

local mouseX, mouseY = 0, 0
local buttons = {}
local fields = {}

local activeField = nil
local modal = nil
local notification = ""
local notificationTimer = 0

local scroll = 0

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

local function projectPath(name)
    return "projects/" .. name
end

local function saveProject()
    if not project then
        return false
    end

    local path = projectPath(project.folder)

    local ok, err = love.filesystem.createDirectory(path)

    if not ok then
        notify("Could not create project directory: " .. tostring(err))
        return false
    end

    local data = serializeProject(project)

    local success, message = love.filesystem.write(
        path .. "/project" .. PROJECT_EXTENSION,
        data
    )

    if not success then
        notify("Save failed: " .. tostring(message))
        return false
    end

    notify("Project saved successfully.")
    return true
end

local function loadProject(folder)
    local path = projectPath(folder)
        .. "/project" .. PROJECT_EXTENSION

    local data, err = love.filesystem.read(path)

    if not data then
        notify("Could not open project: " .. tostring(err))
        return false
    end

    local loaded, parseError = parseProject(data)

    if not loaded then
        notify(parseError)
        return false
    end

    loaded.folder = folder
    project = loaded
    screen = "editor"
    modal = nil

    notify("Project opened successfully.")
    return true
end

local function refreshProjects()
    projects = {}

    if not love.filesystem.getInfo("projects") then
        love.filesystem.createDirectory("projects")
    end

    local items = love.filesystem.getDirectoryItems("projects")

    for _, item in ipairs(items) do
        local path = projectPath(item)
            .. "/project" .. PROJECT_EXTENSION

        local info = love.filesystem.getInfo(path)

        if info and info.type == "file" then
            local data = love.filesystem.read(path)
            local p = parseProject(data)

            if p then
                projects[#projects + 1] = {
                    name = p.name,
                    folder = item,
                    version = p.version
                }
            end
        end
    end

    table.sort(projects, function(a, b)
        return a.name:lower() < b.name:lower()
    end)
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

    local path = projectPath(folder)

    if love.filesystem.getInfo(path) then
        notify("A project with this name already exists.")
        return
    end

    project = {
        name = name,
        folder = folder,
        author = fields.author or "",
        description = fields.description or "",
        version = fields.version ~= "" and fields.version or "1.0.0",
        gridWidth = 20,
        gridHeight = 16,
        stepsPerSecond = 10
    }

    local directories = {
        path,
        path .. "/assets",
        path .. "/assets/sprites",
        path .. "/assets/backgrounds",
        path .. "/assets/sounds",
        path .. "/scenes",
        path .. "/scripts",
        path .. "/data"
    }

    for _, directory in ipairs(directories) do
        local ok, err = love.filesystem.createDirectory(directory)

        if not ok then
            project = nil
            notify("Project creation failed: " .. tostring(err))
            return
        end
    end

    saveProject()

    screen = "editor"
    modal = nil
    activeField = nil

    refreshProjects()
    notify("New project created.")
end

local function openNewProject()
    fields = {
        name = "",
        author = "",
        description = "",
        version = "1.0.0"
    }

    activeField = "name"
    modal = "new"
end

local function openProjectBrowser()
    refreshProjects()
    scroll = 0
    modal = "open"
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
    drawButton("Open Project", 128, 33, 110, 30, openProjectBrowser)

    drawText("Welcome to Sao Visual", 35, 115, titleFont, colors.blue)
    drawText("Visual game development powered by Lua.", 35, 155, font)

    drawPanel(35, 205, w - 70, h - 245)

    drawText("Recent Projects", 50, 220, titleFont)

    if #projects == 0 then
        drawText("No projects found. Create your first project to get started.",
            55, 270, font)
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
                loadProject(p.folder)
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
    drawButton("Projects", 92, 33, 90, 30, function()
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

    drawText("Game Resolution", 30, 255, font)
    drawText(
        project.gridWidth .. " × " .. project.gridHeight
        .. " cells (" .. project.gridWidth * 20
        .. " × " .. project.gridHeight * 20 .. " pixels)",
        30, 280, font
    )

    drawText("Grid cell size: 20 × 20 pixels", 30, 310, font)
    drawText(
        "Game steps per second: " .. project.stepsPerSecond,
        30, 340, font
    )

    drawText("Game Description", 30, 390, font)
    drawText(project.description, 30, 415, smallFont)

    drawText("Sao Visual v" .. APP_VERSION, 15, h - 35, smallFont)
end

local function drawNewProjectModal()
    local w = love.graphics.getWidth()
    local h = love.graphics.getHeight()

    local mw, mh = 460, 365
    local x = (w - mw) / 2
    local y = (h - mh) / 2

    drawPanel(x, y, mw, mh)

    drawPanel(x, y, mw, 35, colors.blue)
    drawText("Create New Project", x + 12, y + 8, font, colors.white)

    drawField("Project Name", "name", x + 25, y + 75, 410, 30)
    drawField("Author", "author", x + 25, y + 135, 410, 30)
    drawField("Description", "description", x + 25, y + 195, 410, 30)
    drawField("Version", "version", x + 25, y + 255, 410, 30)

    drawButton("Create", x + 240, y + 310, 90, 32, createProject)

    drawButton("Cancel", x + 345, y + 310, 90, 32, function()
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
    drawText("Open Project", x + 12, y + 8, font, colors.white)

    drawText("Select a project:", x + 20, y + 50, font)

    local visible = 7

    for i = 1, visible do
        local index = i + scroll
        local p = projects[index]

        if p then
            local py = y + 85 + (i - 1) * 40

            drawPanel(x + 20, py, mw - 40, 34)

            drawText(p.name, x + 30, py + 8, font)

            drawButton("Open", x + mw - 105, py + 3, 70, 28,
                function()
                    loadProject(p.folder)
                end)
        end
    end

    drawButton("Up", x + 20, y + 375, 65, 30, function()
        scroll = math.max(0, scroll - 1)
    end)

    drawButton("Down", x + 95, y + 375, 75, 30, function()
        scroll = math.min(math.max(0, #projects - visible), scroll + 1)
    end)

    drawButton("Close", x + mw - 105, y + 375, 80, 30, function()
        modal = nil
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
    mouseX, mouseY = love.mouse.getPosition()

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
    end

    if modal == "new" then
        drawNewProjectModal()
    elseif modal == "open" then
        drawOpenProjectModal()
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
        end
        return
    end

    if activeField then
        if key == "backspace" then
            local value = fields[activeField] or ""
            local byteoffset = utf8.offset(value, -1)

            if byteoffset then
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
        openProjectBrowser()
    end
end

function love.quit()
    if project then
        saveProject()
    end
end
