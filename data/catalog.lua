-- Folders are relative to data/chars or data/backgrounds.
local states = {
    "100", "101", "102", "103", "104", "105", "106", "151", "152", "154", "155", "156",
    "200", "201", "202", "203", "204", "205", "206",
    "300", "301", "302", "303", "304", "305", "306", "310", "320",
    "321", "322", "323", "324", "325", "326", "410", "420",
    "501", "502", "503", "504", "505", "506", "507", "511", "512", "513",
    "550", "551", "552", "570", "601", "602", "603", "604", "605", "606", "607", "608",
    "611", "616", "700", "710", "720",
}

return {
    match = { rounds = 3, time = 99, health = {1000, 1000}, special = {0, 0} },
    characters = {
        { folder = "CharTemplate", name = "Char Template!", rom = "tpl" },
        { folder = "RyuHD", name = "Ryu", rom = "ryu", hud = "portrait_hd" },
        { folder = "RyuSSF2T", name = "RyuSSF2T", rom = "ryu", hud = "portrait" },
    },
    stages = {
        { folder = "Background1", name = "Background 1", rom = true },
        { folder = "Background2", name = "Background 2", rom = true },
        { folder = "GuileHD", name = "Guile HD", rom = true },
    },
    rom_profiles = {
        tpl = { folder = "CharTemplate", states = states },
        ryu = { folder = "RyuSSF2T", states = states, projectile = "701", tatsumaki = "CharTemplate" },
    },
}
