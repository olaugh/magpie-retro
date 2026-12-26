-- MAME -autoboot_script: external control of the Monty hardware (monty, mmonty).
-- The firmware is not touched. Keys go through the driver's own input fields;
-- the picture comes from the driver's LCD buffer (saved item m_lcd_data).
--
-- Two FIFOs, named by MONTY_CMD and MONTY_REPLY. The machine stands still
-- while no command is running, so a slow host never costs Monty any time.
--   press NAME[+NAME] HOLD GAP   hold the keys HOLD frames, then wait GAP
--   run N                        run N frames
--   quiet N                      run N frames, looking at the display only in the last three
--   peek ADDR LEN                read memory (hex address): "mem HEX"; for the referee, never written
--   snap FILE | save NAME | load NAME | quit
-- The display chips show one row after another, 16 rows in 1/32 s, so for up to
-- two frames after a change the buffer holds half the old and half the new
-- picture. A picture is therefore reported when it has stood still for two
-- frames (or after 12 frames of steady change).
-- Replies: "lcd FRAME HALT HEX" for each changed picture (32 rows of 10 hex
-- digits, leftmost pixel = lowest bit), then "ok FRAME HALT" or "err TEXT".

local cmd, reply
-- ports IN.0 to IN.5 of the driver, bit 0 first
local MATRIX = { "ENTER ERASE OPTION BLANK Z", "Y X W V U", "T S R Q P", "O N M L K", "J I H G F", "E D C B A" }
local fields = {}
local machine, lcd, halt
local quiet = false
local held, hold, left = {}, 0, 0
local last, frame, busy = nil, 0, false
local seen, still, waiting = nil, 0, 0

local function find_devices()
	machine = manager.machine
	-- By port and bit, not by name: MAME pads the names of the letter keys.
	for i, row in ipairs(MATRIX) do
		local port = assert(machine.ioport.ports[":IN." .. (i - 1)], "no key port")
		local bit = 1
		for name in row:gmatch("%S+") do
			fields[name] = assert(port:field(bit), "no key " .. name)
			bit = bit * 2
		end
	end
	local items = machine.devices[":"].items
	-- the extra brackets matter: assert returns its message too, and emu.item takes one argument
	lcd = emu.item((assert(items["0/m_lcd_data"], "no LCD buffer in this driver")))
	halt = emu.item((assert(items["0/m_halt"], "no halt flag in this driver")))
end

local function picture()
	local t = {}
	for y = 0, 31 do
		local v = lcd:read(y)
		t[#t + 1] = string.format("%05x%05x", math.floor(v / 1048576) % 1048576, v % 1048576)
	end
	return table.concat(t)
end

local function say(...)
	reply:write(table.concat({ ... }, " "), "\n")
end

local function release()
	for _, f in ipairs(held) do f:clear_value() end
	held = {}
end

local function execute(line)
	local verb, rest = line:match("^(%S+)%s*(.*)$")
	if verb == "press" then
		local names, h, g = rest:match("^(.-)%s+(%d+)%s+(%d+)$")
		if not names then return "bad press" end
		local list = {}
		for n in names:gmatch("[^+]+") do
			local f = fields[n:upper()]
			if not f then return "no key " .. n end
			list[#list + 1] = f
		end
		for _, f in ipairs(list) do f:set_value(1) end
		held, hold = list, tonumber(h)
		left = hold + tonumber(g)
	elseif verb == "run" then
		if not tonumber(rest) then return "bad run" end
		left = tonumber(rest)
	elseif verb == "quiet" then
		-- as run, but the display is not looked at: for long thinking
		if not tonumber(rest) then return "bad quiet" end
		left = tonumber(rest); quiet = left > 3
	elseif verb == "peek" then
		-- reads the machine's memory for the referee; nothing is ever written
		local a, n = rest:match("^(%x+)%s+(%d+)$")
		if not a then return "bad peek" end
		local mem, t = machine.devices[":maincpu"].spaces["program"], {}
		for i = 0, tonumber(n) - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(tonumber(a, 16) + i)) end
		say("mem", table.concat(t)); left = 0
	elseif verb == "snap" then
		local e = machine.screens[":screen"]:snapshot(rest)
		if e then return "snapshot failed" end
	elseif verb == "save" then
		machine:save(rest); left = 2
	elseif verb == "load" then
		machine:load(rest); left = 2
	elseif verb == "quit" then
		machine:exit()
		return "quit"
	else
		return "unknown command"
	end
end

local quitting = false
local function on_frame()
	if quitting then return end
	if not machine then
		find_devices()
		cmd = assert(io.open(os.getenv("MONTY_CMD"), "r"))
		reply = assert(io.open(os.getenv("MONTY_REPLY"), "w"))
	end
	frame = frame + 1
	if quiet and left > 3 then left = left - 1; return end
	quiet = false
	local p = picture()
	still = p == seen and still + 1 or 0
	seen = p
	waiting = p ~= last and waiting + 1 or 0
	if p ~= last and (still >= 2 or waiting >= 12) then
		last, waiting = p, 0
		say("lcd", string.format("%d", frame), string.format("%d", halt:read(0)), p)
	end
	if #held > 0 then
		hold = hold - 1
		if hold <= 0 then release() end
	end
	left = left - 1
	while left <= 0 do
		if busy then
			say("ok", string.format("%d", frame), string.format("%d", halt:read(0)))
			busy = false
		end
		reply:flush()
		local line = cmd:read("*l")
		if not line then line = "quit" end
		left = 0
		local e = execute(line)
		if e == "quit" then quitting = true; reply:close(); return end
		if e then say("err", e) else busy = true end
	end
end

-- MAME goes on after an error in a frame notifier, at full speed and printing it
-- every frame. So an error here ends the machine instead.
local function guarded()
	local ok, e = pcall(on_frame)
	if ok or quitting then return end
	quitting = true
	io.stderr:write("monty_link: ", tostring(e), "\n")
	if reply then pcall(function() say("err", (tostring(e):gsub("%s+", " "))); reply:close() end) end
	manager.machine:exit()
end

-- the subscription must stay referenced, or it is collected
monty_link_subscription = emu.add_machine_frame_notifier(guarded)
