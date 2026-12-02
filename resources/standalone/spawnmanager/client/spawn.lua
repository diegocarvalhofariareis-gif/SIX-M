-- spawnmanager/client/spawn.lua
-- Client-side spawn handling

local spawnPoints = {}
local currentSpawnPoint = nil

-- Load spawn points from server
RegisterNetEvent('spawnmanager:loadSpawnPoints')
AddEventHandler('spawnmanager:loadSpawnPoints', function(points)
    spawnPoints = points
end)

-- Request spawn points on resource start
Citizen.CreateThread(function()
    TriggerServerEvent('spawnmanager:requestSpawnPoints')
end)

-- Spawn player at coordinates
function spawnPlayer(x, y, z, heading, model)
    local ped = PlayerPedId()

    -- Request model if needed
    if model then
        RequestModel(model)
        while not HasModelLoaded(model) do
            Citizen.Wait(0)
        end
        SetPlayerModel(PlayerId(), model)
        SetModelAsNoLongerNeeded(model)
    end

    -- Set position
    SetEntityCoordsNoOffset(ped, x, y, z, false, false, false)
    SetEntityHeading(ped, heading or 0.0)

    -- Reset player state
    ClearPedTasksImmediately(ped)
    RemoveAllPedWeapons(ped, true)
    SetEntityHealth(ped, GetEntityMaxHealth(ped))
    SetPedArmour(ped, 0)

    -- Fade in
    DoScreenFadeOut(0)
    Citizen.Wait(500)
    DoScreenFadeIn(1000)

    -- Trigger spawn event
    TriggerEvent('spawnmanager:onPlayerSpawned', x, y, z)

    return true
end

exports('spawnPlayer', spawnPlayer)

-- Set custom spawn point
function setSpawnPoint(name, x, y, z, heading)
    spawnPoints[name] = {x = x, y = y, z = z, heading = heading or 0.0}
end

exports('setSpawnPoint', setSpawnPoint)

-- Get all spawn points
function getSpawnPoints()
    return spawnPoints
end

exports('getSpawnPoints', getSpawnPoints)

-- Handle death
Citizen.CreateThread(function()
    while true do
        Citizen.Wait(1000)
        local ped = PlayerPedId()
        if IsEntityDead(ped) then
            -- Wait for respawn timer
            Citizen.Wait(5000)

            -- Respawn at last spawn point or default
            if currentSpawnPoint then
                spawnPlayer(currentSpawnPoint.x, currentSpawnPoint.y, currentSpawnPoint.z, currentSpawnPoint.heading)
            else
                -- Default spawn
                spawnPlayer(-1035.71, -2731.87, 13.76, 0.0)
            end
        end
    end
end)

-- Network events
RegisterNetEvent('spawnmanager:forceRespawn')
AddEventHandler('spawnmanager:forceRespawn', function()
    local ped = PlayerPedId()
    if IsEntityDead(ped) then
        Citizen.Wait(1000)
        if currentSpawnPoint then
            spawnPlayer(currentSpawnPoint.x, currentSpawnPoint.y, currentSpawnPoint.z, currentSpawnPoint.heading)
        end
    end
end)