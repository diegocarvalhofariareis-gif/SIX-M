#pragma once

// Auto-generated from six.lua - DO NOT EDIT MANUALLY
// Use build/scripts/embed_lua.py to regenerate

namespace sixm::scripting::lua {

inline constexpr const char* SIX_LUA_SOURCE = R"LUA(
--[[
    six.lua - SixM Standard Library
    Mirrors citizen.lua / FiveM's standard library
    Provides: Promise, EventSystem, ExportSystem, Utilities
]]--

-- ============================================================================
-- Promise Implementation (ES6-style)
-- ============================================================================

local Promise = {}
Promise.__index = Promise

local PENDING = 0
local RESOLVED = 1
local REJECTED = 2

function Promise.new(executor)
    local self = setmetatable({}, Promise)
    self._state = PENDING
    self._value = nil
    self._handlers = {}

    local function resolve(...)
        if self._state ~= PENDING then return end
        self._state = RESOLVED
        self._value = {...}
        for _, handler in ipairs(self._handlers) do
            handler.on_resolved(table.unpack(self._value))
        end
        self._handlers = nil
    end

    local function reject(err)
        if self._state ~= PENDING then return end
        self._state = REJECTED
        self._value = err
        for _, handler in ipairs(self._handlers) do
            handler.on_rejected(err)
        end
        self._handlers = nil
    end

    local ok, err = pcall(executor, resolve, reject)
    if not ok then reject(err) end

    return self
end

function Promise:then(on_resolved, on_rejected)
    return Promise.new(function(resolve, reject)
        local function handle()
            if self._state == RESOLVED then
                if on_resolved then
                    local ok, result = pcall(on_resolved, table.unpack(self._value))
                    if ok then resolve(result) else reject(result) end
                else
                    resolve(table.unpack(self._value))
                end
            elseif self._state == REJECTED then
                if on_rejected then
                    local ok, result = pcall(on_rejected, self._value)
                    if ok then resolve(result) else reject(result) end
                else
                    reject(self._value)
                end
            else
                table.insert(self._handlers, {
                    on_resolved = on_resolved and function(...) resolve(on_resolved(...)) end or resolve,
                    on_rejected = on_rejected and function(err) resolve(on_rejected(err)) end or reject,
                })
            end
        end

        if self._state ~= PENDING then
            Citizen.CreateThread(handle)
        else
            handle()
        end
    end)
end

function Promise:catch(on_rejected)
    return self:then(nil, on_rejected)
end

function Promise:finally(on_finally)
    return self:then(
        function(...)
            on_finally()
            return ...
        end,
        function(err)
            on_finally()
            error(err)
        end
    )
end

function Promise.resolve(value)
    return Promise.new(function(resolve) resolve(value) end)
end

function Promise.reject(err)
    return Promise.new(function(_, reject) reject(err) end)
end

function Promise.all(promises)
    return Promise.new(function(resolve, reject)
        local results = {}
        local remaining = #promises

        if remaining == 0 then
            resolve(results)
            return
        end

        for i, p in ipairs(promises) do
            p:then(
                function(v)
                    results[i] = v
                    remaining = remaining - 1
                    if remaining == 0 then resolve(results) end
                end,
                reject
            )
        end
    end)
end

function Promise.race(promises)
    return Promise.new(function(resolve, reject)
        for _, p in ipairs(promises) do
            p:then(resolve, reject)
        end
    end)
end

-- ============================================================================
-- Event System
-- ============================================================================

local EventSystem = {}
local event_handlers = {}
local event_handlers_server = {}

function EventSystem.AddEventHandler(event_name, handler)
    local resource = GetCurrentResourceName()
    local id = #event_handlers + 1
    event_handlers[event_name] = event_handlers[event_name] or {}
    table.insert(event_handlers[event_name], {id = id, handler = handler, resource = resource})
    return id
end

function EventSystem.RemoveEventHandler(id)
    for event_name, handlers in pairs(event_handlers) do
        for i, h in ipairs(handlers) do
            if h.id == id then
                table.remove(handlers, i)
                return true
            end
        end
    end
    return false
end

function EventSystem.TriggerEvent(event_name, ...)
    local handlers = event_handlers[event_name]
    if not handlers then return end

    for _, h in ipairs(handlers) do
        local ok, err = pcall(h.handler, ...)
        if not ok then
            Citizen.Trace("Error in event handler for " .. event_name .. ": " .. err .. "\n")
        end
    end
end

function EventSystem.TriggerServerEvent(event_name, ...)
    TriggerServerEventInternal(event_name, ...)
end

function EventSystem.RegisterNetEvent(event_name)
    event_handlers_server[event_name] = true
end

-- Lua-side API
AddEventHandler = EventSystem.AddEventHandler
RemoveEventHandler = EventSystem.RemoveEventHandler
TriggerEvent = EventSystem.TriggerEvent
TriggerServerEvent = EventSystem.TriggerServerEvent
RegisterNetEvent = EventSystem.RegisterNetEvent

-- ============================================================================
-- Export System
-- ============================================================================

local exports = {}
local server_exports = {}

local export_mt = {
    __index = function(t, k)
        local resource = rawget(t, '_resource')
        local is_server = rawget(t, '_is_server')
        return function(...)
            if is_server then
                return TriggerServerExport(resource, k, ...)
            else
                return TriggerClientExport(resource, k, ...)
            end
        end
    end,
    __call = function(t, func_name, ...)
        local resource = rawget(t, '_resource')
        local is_server = rawget(t, '_is_server')
        if is_server then
            return TriggerServerExport(resource, func_name, ...)
        else
            return TriggerClientExport(resource, func_name, ...)
        end
    end,
    __pairs = function(t)
        local resource = rawget(t, '_resource')
        local is_server = rawget(t, '_is_server')
        local exp_table = is_server and server_exports or exports
        local resource_exports = exp_table[resource]
        if not resource_exports then return function() return nil end end
        local keys = {}
        for k in pairs(resource_exports) do table.insert(keys, k) end
        local i = 0
        return function()
            i = i + 1
            if keys[i] then return keys[i], resource_exports[keys[i]] end
        end
    end
}

function _G.exports(resource_name)
    local proxy = {_resource = resource_name, _is_server = false}
    return setmetatable(proxy, export_mt)
end

function _G.server_exports(resource_name)
    local proxy = {_resource = resource_name, _is_server = true}
    return setmetatable(proxy, export_mt)
end

-- ============================================================================
-- Utility Functions
-- ============================================================================

-- Table utilities
function table.copy(t, deep)
    local r = {}
    for k, v in pairs(t) do
        if deep and type(v) == "table" then
            r[k] = table.copy(v, true)
        else
            r[k] = v
        end
    end
    return setmetatable(r, getmetatable(t))
end

function table.merge(t1, t2, deep)
    local r = table.copy(t1, deep)
    for k, v in pairs(t2) do
        if deep and type(v) == "table" and type(r[k]) == "table" then
            r[k] = table.merge(r[k], v, true)
        else
            r[k] = v
        end
    end
    return r
end

function table.find(t, predicate)
    for k, v in pairs(t) do
        if predicate(v, k) then return k, v end
    end
    return nil
end

function table.filter(t, predicate)
    local r = {}
    for k, v in pairs(t) do
        if predicate(v, k) then r[k] = v end
    end
    return r
end

function table.map(t, fn)
    local r = {}
    for k, v in pairs(t) do
        r[k] = fn(v, k)
    end
    return r
end

function table.keys(t)
    local r = {}
    for k in pairs(t) do table.insert(r, k) end
    return r
end

function table.values(t)
    local r = {}
    for _, v in pairs(t) do table.insert(r, v) end
    return r
end

function table.empty(t)
    return next(t) == nil
end

function table.count(t)
    local c = 0
    for _ in pairs(t) do c = c + 1 end
    return c
end

-- String utilities
function string.split(str, sep)
    sep = sep or "%s"
    local t = {}
    for s in string.gmatch(str, "([^" .. sep .. "]+)") do
        table.insert(t, s)
    end
    return t
end

function string.trim(str)
    return str:match("^%s*(.-)%s*$")
end

function string.startswith(str, prefix)
    return str:sub(1, #prefix) == prefix
end

function string.endswith(str, suffix)
    return str:sub(-#suffix) == suffix
end

-- Math utilities
function math.clamp(v, min, max)
    return math.max(min, math.min(max, v))
end

function math.lerp(a, b, t)
    return a + (b - a) * t
end

function math.round(v, precision)
    precision = precision or 0
    local mult = 10 ^ precision
    return math.floor(v * mult + 0.5) / mult
end

function math.sign(v)
    return v > 0 and 1 or (v < 0 and -1 or 0)
end

-- Vector utilities
vector3 = {}
vector3.__index = vector3

function vector3.new(x, y, z)
    return setmetatable({x = x or 0, y = y or 0, z = z or 0}, vector3)
end

function vector3:__add(other)
    return vector3.new(self.x + other.x, self.y + other.y, self.z + other.z)
end

function vector3:__sub(other)
    return vector3.new(self.x - other.x, self.y - other.y, self.z - other.z)
end

function vector3:__mul(scalar)
    return vector3.new(self.x * scalar, self.y * scalar, self.z * scalar)
end

function vector3:__div(scalar)
    return vector3.new(self.x / scalar, self.y / scalar, self.z / scalar)
end

function vector3:length()
    return math.sqrt(self.x^2 + self.y^2 + self.z^2)
end

function vector3:length2()
    return self.x^2 + self.y^2 + self.z^2
end

function vector3:normalized()
    local len = self:length()
    if len == 0 then return vector3.new(0, 0, 0) end
    return self / len
end

function vector3:dot(other)
    return self.x * other.x + self.y * other.y + self.z * other.z
end

function vector3:cross(other)
    return vector3.new(
        self.y * other.z - self.z * other.y,
        self.z * other.x - self.x * other.z,
        self.x * other.y - self.y * other.x
    )
end

function vector3:distance(other)
    return (self - other):length()
end

function vector3:__tostring()
    return string.format("vector3(%.2f, %.2f, %.2f)", self.x, self.y, self.z)
end

-- Global vector3 constructor
vector3 = setmetatable(vector3, {
    __call = function(_, x, y, z) return vector3.new(x, y, z) end
})

vector4 = {}
vector4.__index = vector4

function vector4.new(x, y, z, w)
    return setmetatable({x = x or 0, y = y or 0, z = z or 0, w = w or 1}, vector4)
end

function vector4:__add(other)
    return vector4.new(self.x + other.x, self.y + other.y, self.z + other.z, self.w + other.w)
end

function vector4:__sub(other)
    return vector4.new(self.x - other.x, self.y - other.y, self.z - other.z, self.w - other.w)
end

function vector4:__mul(scalar)
    return vector4.new(self.x * scalar, self.y * scalar, self.z * scalar, self.w * scalar)
end

function vector4:__tostring()
    return string.format("vector4(%.2f, %.2f, %.2f, %.2f)", self.x, self.y, self.z, self.w)
end

vector4 = setmetatable(vector4, {
    __call = function(_, x, y, z, w) return vector4.new(x, y, z, w) end
})

-- ============================================================================
-- Citizen Namespace (Core API)
-- ============================================================================

Citizen = Citizen or {}

-- Threading
function Citizen.CreateThread(fn)
    return CreateThreadInternal(fn)
end

function Citizen.CreateThreadNow(fn, ...)
    return CreateThreadNowInternal(fn, ...)
end

function Citizen.Wait(ms)
    WaitInternal(ms)
end

function Citizen.Await(promise)
    return AwaitInternal(promise)
end

function Citizen.InvokeFunctionReference(ref, ...)
    return InvokeFunctionReferenceInternal(ref, ...)
end

-- Time
function Citizen.GetGameTimer()
    return GetGameTimerInternal()
end

-- Logging
function Citizen.Trace(msg)
    TraceInternal(msg)
end

function Citizen.Print(...)
    local args = {...}
    for i, v in ipairs(args) do args[i] = tostring(v) end
    Citizen.Trace(table.concat(args, "\t") .. "\n")
end

-- Resource
function Citizen.GetCurrentResourceName()
    return GetCurrentResourceNameInternal()
end

function Citizen.GetResourceState(name)
    return GetResourceStateInternal(name)
end

-- ============================================================================
-- JSON Support
-- ============================================================================

json = json or {}

function json.encode(value)
    return JsonEncodeInternal(value)
end

function json.decode(str)
    return JsonDecodeInternal(str)
end

-- ============================================================================
-- Debug
-- ============================================================================

debug = debug or {}

function debug.traceback(thread, msg, level)
    return TracebackInternal(thread, msg, level)
end

function debug.getinfo(thread, func, what)
    return GetInfoInternal(thread, func, what)
end

-- ============================================================================
-- Environment Setup
-- ============================================================================

-- Make globals available
_G.Promise = Promise
_G.vector3 = vector3
_G.vector4 = vector4
_G.Citizen = Citizen
_G.json = json
_G.debug = debug

-- Export for require()
return {
    Promise = Promise,
    vector3 = vector3,
    vector4 = vector4,
    Citizen = Citizen,
    json = json,
    debug = debug,
}
)LUA";

} // namespace sixm::scripting::lua