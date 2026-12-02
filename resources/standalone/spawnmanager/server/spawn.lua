-- spawnmanager/server/spawn.lua
-- Server-side spawn management

local spawnPoints = {}
local playerSpawnData = {}

-- Load spawn points from file
local function loadSpawnPoints()
    local file = LoadResourceFile(GetCurrentResourceName(), 'data/spawnpoints.json')
    if file then
        spawnPoints = json.decode(file)
    else
        -- Default spawn points
        spawnPoints = {
            default = {x = -1035.71, y = -2731.87, z = 13.76, heading = 0.0},
            hospital = {x = 338.53, y = -1394.87, z = 32.51, heading = 0.0},
            police = {x = 441.72, y = -982.14, z = 30.69, heading = 0.0},
            airport = {x = -1037.55, y = -2737.97, z = 20.17, heading = 0.0}
        }
        SaveResourceFile(GetCurrentResourceName(), 'data/spawnpoints.json', json.encode(spawnPoints), -1)
    end
end

-- Send spawn points to client
RegisterNetEvent('spawnmanager:requestSpawnPoints')
AddEventHandler('spawnmanager:requestSpawnPoints', function()
    TriggerClientEvent('spawnmanager:loadSpawnPoints', source, spawnPoints)
end)

-- Force player respawn
function forceRespawn(playerId)
    TriggerClientEvent('spawnmanager:forceRespawn', playerId)
end

-- Register custom spawn point
function registerSpawnPoint(name, x, y, z, heading)
    spawnPoints[name] = {x = x, y = y, z = z, heading = heading or 0.0}
    SaveResourceFile(GetCurrentResourceName(), 'data/spawnpoints.json', json.encode(spawnPoints), -1)
    TriggerClientEvent('spawnmanager:loadSpawnPoints', -1, spawnPoints)
end

-- Handle player joining
AddEventHandler('playerConnecting', function(name, setKickReason, deferrals)
    local playerId = source
    playerSpawnData[playerId] = {
        lastSpawn = 'default',
        spawnTime = os.time()
    }
end)

-- Handle player death
RegisterNetEvent('spawnmanager:playerDied')
AddEventHandler('spawnmanager:playerDied', function(killer, data)
    local playerId = source
    playerSpawnData[playerId].lastDeath = os.time()
    playerSpawnData[playerId].killer = killer

    -- Auto-respawn after 5 seconds
    Citizen.SetTimeout(5000, function()
        TriggerClientEvent('spawnmanager:forceRespawn', playerId)
    end)
end)

-- Handle manual respawn request
RegisterNetEvent('spawnmanager:requestRespawn')
AddEventHandler('spawnmanager:requestRespawn', function(spawnName)
    local playerId = source
    local spawn = spawnPoints[spawnName] or spawnPoints.default

    TriggerClientEvent('spawnmanager:spawnPlayer', playerId, spawn.x, spawn.y, spawn.z, spawn.heading)
    playerSpawnData[playerId].lastSpawn = spawnName or 'default'
end)

-- Exports
exports('forceRespawn', forceRespawn)
exports('registerSpawnPoint', registerSpawnPoint)

-- Initialize on resource start
AddEventHandler('onResourceStart', function(resourceName)
    if resourceName == GetCurrentResourceName() then
        loadSpawnPoints()
        print('[spawnmanager] Loaded ' .. #spawnPoints .. ' spawn points')
    end
end)

-- Commands
RegisterCommand('setspawn', function(source, args)
    if source == 0 then return end -- Console only

    local name = args[1]
    local x = tonumber(args[2])
    local y = tonumber(args[3])
    local z = tonumber(args[4])
    local heading = tonumber(args[5]) or 0.0

    if not name or not x or not y or not z then
        TriggerClientEvent('chat:addMessage', source, {
            args = {'^1Usage: /setspawn <name> <x> <y> <z> [heading]'}
        })
        return
    end

    registerSpawnPoint(name, x, y, z, heading)
    TriggerClientEvent('chat:addMessage', source, {
        args = {'^2Spawn point "' .. name .. '" registered at ' .. x .. ', ' .. y .. ', ' .. z}
    })
end, true)

RegisterCommand('spawn', function(source, args)
    if source == 0 then return end

    local spawnName = args[1] or 'default'
    TriggerEvent('spawnmanager:requestRespawn', spawnName)
end, false)