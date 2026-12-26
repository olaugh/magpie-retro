-- A stand-in for the parts of MAME's Lua interface that monty_link.lua uses.
-- NOT Monty and NOT an emulation: a toy text display with invented letter
-- shapes. It shows what is typed, has a flashing cursor, and "halts" when idle.
local link, seed = arg[1], 7
local shapes = {}
local function shape(ch)
	if not shapes[ch] then
		local g, s = {}, ch:byte() * 7919 + seed
		for i = 1, 7 do s = (s * 1103 + 12345) % 65536; g[i] = math.floor(s / 64) % 31 + 1 end
		shapes[ch] = g
	end
	return shapes[ch]
end
local buf, halted, idle, clock, down, quit = "", 0, 0, 0, {}, false
local lcd = {}
local function draw()
	for y = 0, 31 do lcd[y] = 0 end
	local s = "NAME-" .. buf
	if math.floor(clock / 15) % 2 == 0 and halted == 0 then s = s .. "_" end
	for i = 1, math.min(#s, 32) do
		local cx, cy = (i - 1) % 8, math.floor((i - 1) / 8)
		for r, bits in ipairs(shape(s:sub(i, i))) do
			lcd[cy * 8 + r - 1] = lcd[cy * 8 + r - 1] + bits * 2 ^ (cx * 5)
		end
	end
end
local function pressed(name)
	halted, idle = 0, 0
	if name == "Erase" then buf = buf:sub(1, -2)
	elseif name == "Enter" then buf = "DONE"
	elseif name == "Option" then buf = down["Z"] and "" or buf
	elseif name == "Blank" then buf = buf .. "-"
	else buf = buf .. name end
end
-- key fields as in the driver's INPUT_PORTS: six ports, five bits each
local ports = {}
for i, row in ipairs({ "Enter Erase Option Blank Z", "Y X W V U", "T S R Q P", "O N M L K", "J I H G F", "E D C B A" }) do
	local byMask, bit = {}, 1
	for name in row:gmatch("%S+") do
		byMask[bit] = {
			set_value = function(_, v) if not down[name] then down[name] = true; pressed(name) end end,
			clear_value = function() down[name] = nil end }
		bit = bit * 2
	end
	ports[":IN." .. (i - 1)] = { field = function(_, m) return byMask[m] end }
end
manager = { machine = {
	ioport = { ports = ports },
	devices = { [":"] = { items = { ["0/m_lcd_data"] = 1, ["0/m_halt"] = 2 } } },
	screens = { [":screen"] = { snapshot = function() end } },
	save = function() end, load = function() end,
	exit = function() quit = true end } }
local cb
emu = {
	item = function(i) return { read = function(_, o) if i == 1 then return lcd[o] else return halted end end } end,
	add_machine_frame_notifier = function(f) cb = f; return {} end }
dofile(link)
while not quit do
	clock, idle = clock + 1, idle + 1
	if idle > 600 then halted = 1 end
	draw(); cb()
end
