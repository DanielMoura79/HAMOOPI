-- Emit delimiter-safe records for Python asset packers.
local chunk = assert(loadfile(assert(arg[1], "pass a configuration file"), "t", {}))
local config = chunk()
assert(type(config) == "table", "expected a configuration table")
local function hex(value)
    return (value:gsub(".", function(c) return string.format("%02x", c:byte()) end))
end
for section, values in pairs(config) do
    assert(type(section) == "string" and type(values) == "table", "expected a named section")
    print("section", hex(section))
    for key, value in pairs(values) do
        local kind = type(value)
        assert(type(key) == "string" and (kind == "string" or kind == "number" or kind == "boolean"),
               "expected a named scalar")
        print("value", hex(section), hex(key), kind, hex(tostring(value)))
    end
end
