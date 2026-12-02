-- chat/shared/config.lua
-- Shared chat configuration

ChatConfig = {
    -- Message formatting
    formats = {
        default = '^7[{0}] {1}: {2}',
        action = '^3* {0} {1}',
        system = '^5[SYSTEM] {0}',
        whisper = '^6[PM] {0} -> {1}: {2}',
        ooc = '^8[OOC] {0}: {1}',
        admin = '^1[ADMIN] {0}: {1}',
        death = '^1{0} was killed by {1} ({2})'
    },

    -- Colors
    colors = {
        default = {255, 255, 255},
        system = {255, 165, 0},
        admin = {255, 0, 0},
        whisper = {255, 105, 180},
        ooc = {128, 128, 128},
        death = {255, 0, 0},
        success = {0, 255, 0},
        error = {255, 0, 0},
        warning = {255, 255, 0},
        info = {0, 191, 255}
    },

    -- Limits
    maxMessageLength = 500,
    maxHistoryLength = 100,
    cooldownMs = 1000, -- 1 second between messages

    -- Channels
    channels = {
        {name = 'global', label = 'Global', color = {255, 255, 255}, permission = nil},
        {name = 'local', label = 'Local', color = {200, 200, 200}, permission = nil, range = 50.0},
        {name = 'whisper', label = 'Whisper', color = {255, 105, 180}, permission = nil},
        {name = 'ooc', label = 'OOC', color = {128, 128, 128}, permission = 'chat.ooc'},
        {name = 'admin', label = 'Admin', color = {255, 0, 0}, permission = 'chat.admin'},
        {name = 'faction', label = 'Faction', color = {0, 255, 0}, permission = 'chat.faction'},
        {name = 'police', label = 'Police', color = {0, 0, 255}, permission = 'chat.police'},
        {name = 'ems', label = 'EMS', color = {255, 255, 0}, permission = 'chat.ems'}
    },

    -- Commands
    commands = {
        {name = 'me', description = 'Action message', permission = nil, usage = '/me <action>'},
        {name = 'do', description = 'Description message', permission = nil, usage = '/do <description>'},
        {name = 'w', description = 'Whisper to player', permission = nil, usage = '/w <id> <message>'},
        {name = 'r', description = 'Reply to last whisper', permission = nil, usage = '/r <message>'},
        {name = 'ooc', description = 'Out of character chat', permission = 'chat.ooc', usage = '/ooc <message>'},
        {name = 'clear', description = 'Clear chat', permission = 'chat.clear', usage = '/clear'},
        {name = 'mute', description = 'Mute player', permission = 'chat.mute', usage = '/mute <id> [time] [reason]'},
        {name = 'unmute', description = 'Unmute player', permission = 'chat.unmute', usage = '/unmute <id>'},
        {name = 'announce', description = 'Server announcement', permission = 'chat.announce', usage = '/announce <message>'},
        {name = 'say', description = 'Say as admin', permission = 'chat.admin', usage = '/say <message>'},
        {name = 'channels', description = 'List available channels', permission = nil, usage = '/channels'}
    },

    -- Emotes
    emotes = {
        sit = {anim = 'WORLD_HUMAN_PICNIC', label = 'Sit'},
        lean = {anim = 'WORLD_HUMAN_LEANING', label = 'Lean'},
        smoke = {anim = 'WORLD_HUMAN_SMOKING', label = 'Smoke'},
        drink = {anim = 'WORLD_HUMAN_DRINKING', label = 'Drink'},
        phone = {anim = 'WORLD_HUMAN_STAND_MOBILE', label = 'Phone'},
        clipboard = {anim = 'WORLD_HUMAN_CLIPBOARD', label = 'Clipboard'},
        binoculars = {anim = 'WORLD_HUMAN_BINOCULARS', label = 'Binoculars'},
        camera = {anim = 'WORLD_HUMAN_PAPARAZZI', label = 'Camera'},
        fish = {anim = 'WORLD_HUMAN_STAND_FISHING', label = 'Fish'},
        yoga = {anim = 'WORLD_HUMAN_YOGA', label = 'Yoga'},
        workout = {anim = 'WORLD_HUMAN_WORKOUT', label = 'Workout'},
        meditate = {anim = 'WORLD_HUMAN_MEDITATE', label = 'Meditate'},
        sunbathe = {anim = 'WORLD_HUMAN_SUNBATHE', label = 'Sunbathe'},
        weld = {anim = 'WORLD_HUMAN_WELDING', label = 'Weld'},
        mechanic = {anim = 'WORLD_HUMAN_VEHICLE_MECHANIC', label = 'Mechanic'},
        cop = {anim = 'WORLD_HUMAN_COP_IDLES', label = 'Cop Idle'},
        guard = {anim = 'WORLD_HUMAN_GUARD_STAND', label = 'Guard'},
        bum = {anim = 'WORLD_HUMAN_BUM_STANDING', label = 'Bum Stand'},
        bum_sit = {anim = 'WORLD_HUMAN_BUM_SLUMPED', label = 'Bum Sit'},
        homeless = {anim = 'WORLD_HUMAN_HOMELESS', label = 'Homeless'},
        prostitute = {anim = 'WORLD_HUMAN_PROSTITUTE_HIGH_CLASS', label = 'Prostitute'},
        stripper = {anim = 'WORLD_HUMAN_STRIP_WATCH_STAND', label = 'Stripper'},
        dj = {anim = 'WORLD_HUMAN_DJ', label = 'DJ'},
        musician = {anim = 'WORLD_HUMAN_MUSICIAN', label = 'Musician'},
        janitor = {anim = 'WORLD_HUMAN_JANITOR', label = 'Janitor'},
        gardener = {anim = 'WORLD_HUMAN_GARDENER_PLANT', label = 'Gardener'},
        tourist = {anim = 'WORLD_HUMAN_TOURIST_MAP', label = 'Tourist'},
        tourist_mobile = {anim = 'WORLD_HUMAN_TOURIST_MOBILE', label = 'Tourist Mobile'},
        atm = {anim = 'WORLD_HUMAN_ATM', label = 'ATM'},
        mailbox = {anim = 'WORLD_HUMAN_MAILBOX', label = 'Mailbox'},
        parking_meter = {anim = 'WORLD_HUMAN_PARKING_METER', label = 'Parking Meter'},
        vehicle_mechanic = {anim = 'WORLD_HUMAN_VEHICLE_MECHANIC', label = 'Vehicle Mechanic'},
        cop_idle = {anim = 'WORLD_HUMAN_COP_IDLES', label = 'Cop Idle'},
        guard_patrol = {anim = 'WORLD_HUMAN_GUARD_PATROL', label = 'Guard Patrol'},
        security = {anim = 'WORLD_HUMAN_SECURITY_SHINE_TORCH', label = 'Security'},
        paper = {anim = 'WORLD_HUMAN_PAPER', label = 'Read Paper'},
        tablet = {anim = 'WORLD_HUMAN_TABLET', label = 'Tablet'},
        mobile = {anim = 'WORLD_HUMAN_MOBILE_FILM_SHOCKING', label = 'Film Shocking'}
    }
}

-- Get format for message type
function ChatConfig.GetFormat(type)
    return ChatConfig.formats[type] or ChatConfig.formats.default
end

-- Get color for type
function ChatConfig.GetColor(type)
    return ChatConfig.colors[type] or ChatConfig.colors.default
end

-- Get channel by name
function ChatConfig.GetChannel(name)
    for _, channel in ipairs(ChatConfig.channels) do
        if channel.name == name then return channel end
    end
    return nil
end

-- Get command by name
function ChatConfig.GetCommand(name)
    for _, cmd in ipairs(ChatConfig.commands) do
        if cmd.name == name then return cmd end
    end
    return nil
end

-- Get emote by name
function ChatConfig.GetEmote(name)
    return ChatConfig.emotes[name]
end

-- Check if player has permission
function ChatConfig.HasPermission(player, permission)
    -- In production, check player permissions/ACE
    return true
end