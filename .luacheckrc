-- SixM luacheck Configuration
-- Place in project root as .luacheckrc

-- Global standards
std = "lua54"

-- Max line length
max_line_length = 120

-- Indentation
indent_size = 4

-- Global definitions (read-only)
read_globals = {
  -- SixM/Citizen API
  "Citizen",
  "Promise",
  "vector3",
  "vector4",
  "json",
  "debug",
  "console",
  "exports",
  "server_exports",
  "AddEventHandler",
  "RemoveEventHandler",
  "TriggerEvent",
  "TriggerServerEvent",
  "RegisterNetEvent",
  "GetCurrentResourceName",
  "GetResourceState",
  "CreateThread",
  "Wait",
  "Await",
  "InvokeFunctionReference",
  "GetGameTimer",
  "GetFrameTime",
  "GetPlayerPed",
  "GetPlayerName",
  "GetPlayerServerId",
  "GetPlayerFromServerId",
  "DoesEntityExist",
  "GetEntityCoords",
  "SetEntityCoords",
  "GetEntityModel",
  "SetEntityModel",
  "InvokeNative",
  "GetHashKey",
  "Vdist",
  "Vdist2",
  "GetDistanceBetweenCoords",
  -- Lua stdlib
  "_G",
  "_VERSION",
  "assert",
  "collectgarbage",
  "dofile",
  "error",
  "getmetatable",
  "ipairs",
  "load",
  "loadfile",
  "next",
  "pairs",
  "pcall",
  "print",
  "rawequal",
  "rawget",
  "rawlen",
  "rawset",
  "select",
  "setmetatable",
  "tonumber",
  "tostring",
  "type",
  "xpcall",
  -- String
  "string",
  -- Table
  "table",
  -- Math
  "math",
  -- Coroutine
  "coroutine",
  -- IO (blocked in sandbox but allowed in server)
  "io",
  "os",
  -- Package (blocked in sandbox but allowed in server)
  "package",
  "require",
  -- UTF8
  "utf8"
}

-- Global definitions (writable)
globals = {
  -- Resource-specific globals
  "Config",
  "Config",
  "SharedConfig",
  "ServerConfig",
  "ClientConfig",
  -- Resource state
  "ResourceName",
  "ResourcePath",
  -- Common patterns
  "ESX",
  "QBCore",
  "Framework"
}

-- Ignore files
exclude_files = {
  "six.lua",
  "six.ts",
  "*/node_modules/*",
  "*/build/*",
  "*/dist/*",
  "*/.git/*"
}

-- Ignore specific warnings
ignore = {
  "212", -- Unused argument (common in callbacks)
  "213", -- Unused loop variable
  "542", -- Empty if branch (sometimes intentional)
  "611", -- Line too long (handled by stylua)
  "612", -- Line too long (handled by stylua)
  "613", -- Trailing whitespace (handled by stylua)
  "614", -- Trailing whitespace (handled by stylua)
  "621", -- Inconsistent indentation (handled by stylua)
  "631", -- Max line length (handled by stylua)
}

-- Per-file overrides
files["core/scripting/lua/six.lua"] = {
  ignore = { "211", "212", "213", "611", "612", "613", "614" }
}

files["**/tests/**/*.lua"] = {
  globals = {
    "describe",
    "it",
    "before_each",
    "after_each",
    "assert",
    "spy",
    "stub",
    "mock"
  }
}