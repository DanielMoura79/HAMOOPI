-- Used by both the SDL loader and the ROM build.
local function check(condition, field)
    assert(condition, "invalid catalog field: " .. field)
end

local function integer(value, low, high, field)
    check(math.type(value) == "integer" and value >= low and value <= high, field)
end

local function identifier(value, field)
    check(type(value) == "string" and #value <= 24 and value:match("^[%a_][%w_%-]*$"), field)
end

local function symbol(value, field)
    identifier(value, field)
    check(not value:find("-", 1, true), field)
end

local function list(value, minimum, maximum, field)
    check(type(value) == "table" and #value >= minimum and #value <= maximum, field)
    for key in pairs(value) do
        integer(key, 1, #value, field)
    end
    for i = 1, #value do
        check(value[i] ~= nil, field)
    end
end

local function entry(row, field)
    check(type(row) == "table", field)
    identifier(row.folder, field .. ".folder")
    check(type(row.name) == "string" and #row.name > 0 and #row.name <= 49
          and not row.name:find("%c"), field .. ".name")
    if row.rom ~= nil then
        check(#row.name <= 15 and not row.name:find("[^ -~]"), field .. ".name for ROMs")
    end
end

local default_rom_arena = { floor_y = 204, left_x = 30, right_x = 482, p1_x = 176, p2_x = 336 }

return function(catalog, load_stage)
    check(type(catalog) == "table" and type(catalog.match) == "table", "match")
    local match = catalog.match
    integer(match.rounds, 1, 5, "match.rounds")
    integer(match.time, 1, 99, "match.time")
    for _, field in ipairs({"health", "special"}) do
        list(match[field], 2, 2, "match." .. field)
        for i = 1, 2 do
            integer(match[field][i], 0, 1000, "match." .. field)
        end
    end

    list(catalog.characters, 1, 8, "characters")
    local rom_count, huds = 0, {}
    local fighters = {}
    for _, row in ipairs(catalog.characters) do
        entry(row, "characters")
        check(not fighters[row.folder], "duplicate characters.folder")
        fighters[row.folder] = true
        if row.rom ~= nil then
            check(row.rom == "tpl" or row.rom == "ryu", "characters.rom")
            rom_count = rom_count + 1
            if row.rom == "ryu" then
                symbol(row.hud, "characters.hud")
                check(row.hud == "portrait" or row.hud:match("^portrait_"), "characters.hud prefix")
                check(not huds[row.hud], "duplicate characters.hud")
                huds[row.hud] = true
            end
        end
    end

    list(catalog.stages, 1, 8, "stages")
    local stage_count, symbols = 0, {}
    local stages = {}
    for _, row in ipairs(catalog.stages) do
        entry(row, "stages")
        check(not stages[row.folder], "duplicate stages.folder")
        stages[row.folder] = true
        local rom = row.rom
        if rom ~= nil then
            check(rom == true, "stages.rom")
        end
        if rom and load_stage then
            local config = load_stage(row.folder)
            local field = "backgrounds/" .. row.folder .. "/config.lua"
            check(type(config) == "table", field)
            rom = config.ROM
            check(type(rom) == "table", "stages.rom")
            row.rom = rom
            local arena = config.ROM_ARENA
            if arena == nil then
                arena = default_rom_arena
            end
            field = field .. ".ROM_ARENA"
            check(type(arena) == "table", field)
            integer(arena.floor_y, 0, 223, field .. ".floor_y")
            integer(arena.left_x, 0, 511, field .. ".left_x")
            integer(arena.right_x, arena.left_x + 1, 512, field .. ".right_x")
            integer(arena.p1_x, arena.left_x, arena.right_x - 1, field .. ".p1_x")
            integer(arena.p2_x, arena.p1_x + 1, arena.right_x, field .. ".p2_x")
            row.rom_arena = arena
            symbol(rom.symbol, "stages.rom.symbol")
            check(rom.symbol == "stage" or rom.symbol:match("^stage_"), "stages.rom.symbol prefix")
            check(not symbols[rom.symbol], "duplicate stages.rom.symbol")
            symbols[rom.symbol] = true
            stage_count = stage_count + 1
            integer(rom.map_x, 8, 311, "stages.rom.map_x")
            integer(rom.map_y, 8, 215, "stages.rom.map_y")
            integer(rom.snes_x, 0, 31, "stages.rom.snes_x")
            integer(rom.snes_y, 3, 15, "stages.rom.snes_y")
            integer(rom.crop_x, 0, 4096, "stages.rom.crop_x")
            integer(rom.crop_y, 0, 4096, "stages.rom.crop_y")
            if rom.width ~= nil or rom.height ~= nil then
                integer(rom.width, 512, 4096, "stages.rom.width")
                integer(rom.height, 224, 4096, "stages.rom.height")
            end
            check(rom.palette == nil or rom.palette == "night" or rom.palette == "guile", "stages.rom.palette")
        end
    end

    if load_stage then
        integer(rom_count, 1, 3, "console character count")
        integer(stage_count, 1, 8, "console stage count")
        check(type(catalog.rom_profiles) == "table", "rom_profiles")
        for _, kind in ipairs({"tpl", "ryu"}) do
            local row = catalog.rom_profiles[kind]
            check(type(row) == "table", "rom_profiles." .. kind)
            identifier(row.folder, "rom_profiles.folder")
            list(row.states, 1, 100, "rom_profiles.states")
            check(row.states[1] == "100", "rom_profiles.states must begin at 100")
            local previous = 0
            for _, state in ipairs(row.states) do
                check(type(state) == "string" and state:match("^[1-9]%d%d$")
                      and tonumber(state) > previous and state ~= "701", "rom_profiles.states")
                previous = tonumber(state)
            end
            if kind == "ryu" then
                check(row.projectile == "701", "rom_profiles.ryu.projectile")
                if row.tatsumaki then
                    identifier(row.tatsumaki, "rom_profiles.ryu.tatsumaki")
                end
            end
        end
    end
    return catalog
end
