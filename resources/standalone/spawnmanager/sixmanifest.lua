-- spawnmanager - SixM Resource
-- Handles player spawning and respawn logic

fx_version 'sixm'
game 'gta6'
lua_version '5.4'

name 'spawnmanager'
version '1.0.0'
description 'Player spawn management for SixM'
author 'SixM Project'

client_scripts {
    'client/spawn.lua'
}

server_scripts {
    'server/spawn.lua'
}

exports {
    'spawnPlayer',
    'setSpawnPoint',
    'getSpawnPoints'
}

server_exports {
    'forceRespawn',
    'registerSpawnPoint'
}

dependencies {
    'sixm-core'
}

files {
    'data/spawnpoints.json'
}