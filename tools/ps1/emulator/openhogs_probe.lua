-- OpenHogs probe for PCSX-Redux.
--
-- Lets an outside tool drive the emulator through plain text files, so the
-- PS1 version of Hogs of War can be measured without anyone at the pad:
--
--   C:/PS1/out/cmd.txt     commands, one per line, appended by the caller;
--                          lines already executed are remembered by count.
--   C:/PS1/out/status.txt  rewritten every second: frame, queue, last command.
--   C:/PS1/out/log.txt     one line per executed command or error.
--
-- Commands (executed in order, one step per video frame):
--   press <BUTTON[+BUTTON...]> <frames>  hold buttons, then release them
--   wait <frames>                        do nothing for a while
--   ram <name>                           write the 2 MiB main RAM to out/<name>.ram
--   shot <name>                          write the display to out/<name>.shot
--                                        (header: u16 width, u16 height, u8 bpp24)
--   save <name> / load <name>            save state in C:/PS1/states/<name>.sstate
--   watch <name> <addr hex> <bytes> <every>  append hex of that memory to out/<name>.csv
--   unwatch <name>
--   until <addr hex> <value hex|nonzero|pointer> <frames> [BUTTON]
--                                        wait (at most frames) until the word at addr has
--                                        that value, tapping BUTTON every 30 frames meanwhile
--   poke <addr hex> <bytes hex>          write bytes into RAM (e.g. a mission number)
--   reload                               run this script again (after editing it)
--   quit
--
-- Written for OpenHogs block 29 (ps1-reference). Uses only the PCSX-Redux Lua
-- API (https://github.com/grumpycoders/pcsx-redux, MIT).

local OUT = 'C:/PS1/out/'
local SCRIPT = 'C:/PS1/scripts/openhogs_probe.lua'
local STATES = 'C:/PS1/states/'
local BUTTON = PCSX.CONSTS.PAD.BUTTON
local pad = PCSX.SIO0.slots[1].pads[1]

local frame = 0
local linesDone = 0
local queue = {}
local current = nil      -- command being executed, with its remaining frames
local heldButtons = {}
local watches = {}
local lastCommand = '-'

-- Only one emulator may obey cmd.txt. Each probe writes its own id to
-- out/owner.txt when it starts; a probe whose id is no longer there (a newer
-- emulator was started) stops reading commands.
local instanceId = tostring(os.time()) .. '-' .. tostring(math.random(1000000))

local function log(text)
    local f = io.open(OUT .. 'log.txt', 'a')
    if f then f:write(string.format('[%d] %s\n', frame, text)); f:close() end
end

local function writeFile(path, data)
    local f = assert(io.open(path, 'wb'))
    f:write(data)
    f:close()
end

local function ramBytes(address, size)
    local offset = bit.band(address, 0x1fffff)
    return ffi.string(PCSX.getMemPtr() + offset, size)
end

local function releaseButtons()
    for _, b in ipairs(heldButtons) do pad.clearOverride(b) end
    heldButtons = {}
end

local function ownsCommands()
    local f = io.open(OUT .. 'owner.txt', 'r')
    if not f then return false end
    local owner = f:read('*l')
    f:close()
    return owner == instanceId
end

local function readNewCommands()
    if not ownsCommands() then return end
    local f = io.open(OUT .. 'cmd.txt', 'r')
    if not f then return end
    local index = 0
    for line in f:lines() do
        index = index + 1
        if index > linesDone and line:match('%S') then table.insert(queue, line) end
    end
    f:close()
    if index > linesDone then linesDone = index end
end

local function startCommand(line)
    local words = {}
    for w in line:gmatch('%S+') do table.insert(words, w) end
    local name = words[1]
    lastCommand = line
    if name == 'press' then
        for b in words[2]:gmatch('[^+]+') do
            local id = BUTTON[b:upper()]
            if not id then error('unknown button ' .. b) end
            pad.setOverride(id)
            table.insert(heldButtons, id)
        end
        return { frames = tonumber(words[3] or 4), onEnd = releaseButtons }
    elseif name == 'wait' then
        return { frames = tonumber(words[2]) }
    elseif name == 'ram' then
        writeFile(OUT .. words[2] .. '.ram', ramBytes(0x80000000, 0x200000))
    elseif name == 'shot' then
        local s = PCSX.GPU.takeScreenShot()
        local header = string.char(bit.band(s.width, 255), bit.rshift(s.width, 8),
                                   bit.band(s.height, 255), bit.rshift(s.height, 8),
                                   (s.bpp == 'BPP_24') and 1 or 0)
        writeFile(OUT .. words[2] .. '.shot', header .. tostring(s.data))
    elseif name == 'save' then
        writeFile(STATES .. words[2] .. '.sstate', tostring(PCSX.createSaveState()))
    elseif name == 'load' then
        local file = Support.File.open(STATES .. words[2] .. '.sstate')
        PCSX.loadSaveState(file)
        file:close()
    elseif name == 'watch' then
        watches[words[2]] = { address = tonumber(words[3], 16), size = tonumber(words[4]),
                              every = tonumber(words[5] or 1) }
    elseif name == 'unwatch' then
        watches[words[2]] = nil
    elseif name == 'until' then
        local address, button = tonumber(words[2], 16), words[5] and BUTTON[words[5]:upper()]
        local mode = words[3]
        local wanted = (mode ~= 'nonzero' and mode ~= 'pointer') and tonumber(mode, 16) or nil
        local word = function()
            local b = ramBytes(address, 4)
            return b:byte(1) + b:byte(2) * 256 + b:byte(3) * 65536 + b:byte(4) * 16777216
        end
        local step = { frames = tonumber(words[4]), waited = 0 }
        step.tick = function()            -- called every frame while waiting
            step.waited = step.waited + 1
            if button then
                if step.waited % 30 == 0 then pad.setOverride(button) end
                if step.waited % 30 == 4 then pad.clearOverride(button) end
            end
            local value = word()
            local met
            if wanted then met = value == wanted
            elseif mode == 'pointer' then met = value >= 0x80000000 and value < 0x80200000
            else met = value ~= 0 end
            if met then
                if button then pad.clearOverride(button) end
                log('until ' .. words[2] .. ' met after ' .. step.waited .. ' frames')
                step.frames = 1
            end
        end
        return step
    elseif name == 'poke' then
        local offset = bit.band(tonumber(words[2], 16), 0x1fffff)
        local memory = PCSX.getMemPtr()
        local hex = words[3]
        for i = 0, #hex / 2 - 1 do
            memory[offset + i] = tonumber(hex:sub(2 * i + 1, 2 * i + 2), 16)
        end
    elseif name == 'reload' then
        -- The new copy replaces this listener and skips the commands done so far.
        PCSX.nextTick(function() dofile(SCRIPT) end)
    elseif name == 'quit' then
        log('quit')
        PCSX.quit(0)
    else
        error('unknown command ' .. tostring(name))
    end
    return nil
end

local function writeWatches()
    for name, w in pairs(watches) do
        if frame % w.every == 0 then
            local bytes = ramBytes(w.address, w.size)
            local hex = bytes:gsub('.', function(c) return string.format('%02x', c:byte()) end)
            local f = io.open(OUT .. name .. '.csv', 'a')
            if f then f:write(frame, ',', hex, '\n'); f:close() end
        end
    end
end

local function onFrame()
    frame = frame + 1
    if frame % 15 == 0 then readNewCommands() end
    writeWatches()
    if current then
        if current.tick then current.tick() end
        current.frames = current.frames - 1
        if current.frames > 0 then return end
        if current.onEnd then current.onEnd() end
        current = nil
    end
    while not current and #queue > 0 do
        local line = table.remove(queue, 1)
        local ok, result = pcall(startCommand, line)
        if ok then
            log('ok ' .. line)
            current = result
        else
            log('error ' .. line .. ': ' .. tostring(result))
        end
    end
    if frame % 60 == 0 and ownsCommands() then
        writeFile(OUT .. 'status.txt', string.format('frame %d\nqueue %d\nlast %s\n', frame, #queue, lastCommand))
    end
end

-- Kept in a global so the listener is not garbage collected; a reload
-- removes the previous one first.
if OpenHogsProbeListener then OpenHogsProbeListener:remove() end
OpenHogsProbeListener = PCSX.Events.createEventListener('GPU::Vsync', function()
    local ok, err = pcall(onFrame)
    if not ok then log('frame error: ' .. tostring(err)) end
end)
-- Commands already in cmd.txt belong to an earlier run: skip them.
do
    local f = io.open(OUT .. 'cmd.txt', 'r')
    if f then for _ in f:lines() do linesDone = linesDone + 1 end f:close() end
end
writeFile(OUT .. 'owner.txt', instanceId .. '\n')
log('probe started ' .. instanceId)
