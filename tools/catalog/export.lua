-- The build consumes records emitted by the same validator as the game.
local data = assert(arg[1], "pass the data directory")
local validate = assert(loadfile(data .. "/catalog_schema.lua", "t"))()
local function stage_config(folder)
    local path = data .. "/backgrounds/" .. folder .. "/config.lua"
    return assert(loadfile(path, "t", {}))()
end
local catalog = validate(assert(loadfile(data .. "/catalog.lua", "t", {}))(), stage_config)
local match = catalog.match
print("match", match.rounds, match.time, match.health[1], match.special[1], match.health[2], match.special[2])
for _, row in ipairs(catalog.characters) do
    if row.rom then
        print("fighter", row.folder, row.name, row.rom, row.hud or "tpl_face")
    end
end
for _, row in ipairs(catalog.stages) do
    local rom = row.rom
    if rom then
        local arena = row.rom_arena
        print("stage", row.folder, row.name, rom.symbol, rom.map_x, rom.map_y, rom.snes_x, rom.snes_y,
              rom.crop_x, rom.crop_y, rom.width or 0, rom.height or 0, rom.palette or "default",
              arena.floor_y, arena.left_x, arena.right_x, arena.p1_x, arena.p2_x)
    end
end
for _, kind in ipairs({"tpl", "ryu"}) do
    local row = catalog.rom_profiles[kind]
    print("profile", kind, row.folder, table.concat(row.states, " "), row.projectile or "-", row.tatsumaki or "-")
end
