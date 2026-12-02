-- chat - SixM Resource
-- Chat system with commands, channels, and formatting

fx_version 'sixm'
game 'gta6'
lua_version '5.4'

name 'chat'
version '1.0.0'
description 'Chat system for SixM'
author 'SixM Project'

client_scripts {
    'client/chat.lua'
}

server_scripts {
    'server/chat.lua'
}

shared_scripts {
    'shared/config.lua'
}

exports {
    'sendMessage',
    'registerCommand',
    'addSuggestion'
}

server_exports {
    'broadcastMessage',
    'sendSystemMessage',
    'mutePlayer',
    'unmutePlayer'
}

dependencies {
    'sixm-core'
}

files {
    'data/emotes.json',
    'ui/chat.html',
    'ui/chat.css',
    'ui/chat.js'
}