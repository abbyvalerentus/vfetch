-- SPDX-License-Identifier: Unlicense

local trigraphs = {
  ["="] = "#", ["/"] = "\\", ["'"] = "^", ["("] = "[", [")"] = "]",
  ["!"] = "|", ["<"] = "{", [">"] = "}", ["-"] = "~"
}

local function read_source(path)
  local file = assert(io.open(path, "rb"))
  local text = assert(file:read("*a")):gsub("\r\n", "\n"):gsub("\r", "\n"):gsub("%?%?([=/'()!<>%-])", trigraphs)
  assert(file:close())
  local lines, parts, count, begin, physical = {}, {}, 0, 1, 1
  while true do
    lines[count + 1] = physical
    local newline = text:find("\n", begin, true)
    if not newline then
      parts[#parts + 1] = text:sub(begin)
      break
    end
    local splice = text:sub(newline - 1, newline - 1) == "\\"
    local part = text:sub(begin, splice and newline - 2 or newline)
    parts[#parts + 1] = part
    begin, count, physical = newline + 1, count + #part, physical + 1
  end
  return table.concat(parts), lines
end

local function identify(text, report, keep_literals)
  local parts, begin, index = {}, 1, 1
  while index <= #text do
    local byte = text:sub(index, index)
    local pair = text:sub(index, index + 1)
    local stop
    local literal = byte == '"' or byte == "'"
    if literal then
      stop = index + 1
      while stop <= #text and text:sub(stop, stop) ~= byte do
        stop = stop + (text:sub(stop, stop) == "\\" and 2 or 1)
      end
    elseif pair == "/*" then
      local close = text:find("*/", index + 2, true)
      stop = close and close + 1 or #text
    elseif pair == "//" then
      stop = (text:find("\n", index, true) or (#text + 1)) - 1
      report(index, "use /* */ comments")
    end
    if stop then
      if not literal or not keep_literals then
        parts[#parts + 1] = text:sub(begin, index - 1)
        parts[#parts + 1] = (text:sub(index, stop):gsub("[^\n]", " "))
        begin = stop + 1
      end
      index = stop + 1
    else
      index = index + 1
    end
  end
  parts[#parts + 1] = text:sub(begin)
  return table.concat(parts)
end

local function normalize(text)
  return (text:gsub("%s+", " "):match("^%s*(.-)%s*$"))
end

local function lint(path, mode)
  local source, positions = read_source(path)
  local passed = true
  local function report(offset, message)
    local line = offset
    while not positions[line] do
      line = line - 1
    end
    io.stderr:write(("%s:%d: %s\n"):format(path, positions[line], message))
    passed = false
  end
  local code = identify(source, mode == "comments" and report or function() end)
  local opened, start = {}, 1
  for line in (code .. "\n"):gmatch("(.-)\n") do
    local raw = source:sub(start, start + #line - 1)
    local name, stop = line:match("^%s*#%s*([%a_][%w_]*)()")
    if not name then
      name, stop = line:match("^%s*%%:%s*([%a_][%w_]*)()")
    end
    if mode == "--endif" and (name == "if" or name == "ifdef" or name == "ifndef") then
      local condition = identify(raw:sub(stop), function() end, true)
      opened[#opened + 1] = normalize(condition)
    elseif mode == "--endif" and name == "endif" then
      local condition = table.remove(opened)
      local comment = raw:sub(stop):match("^%s*/%*(.-)%*/%s*$")
      if not condition or not comment or normalize(comment) ~= condition then
        report(start, condition and ("expected #endif /* " .. condition .. " */")
               or "#endif has no opening conditional")
      end
    elseif mode == "--undef" and name == "undef" then
      local macro, suffix = raw:sub(stop):match("^%s+([%a_][%w_]*)(.*)$")
      local comment = suffix and suffix:match("^%s*/%*(.-)%*/%s*$")
      if macro and (not comment or normalize(comment) ~= macro) then
        report(start, ("expected #undef %s /* %s */"):format(macro, macro))
      end
    end
    start = start + #line + 1
  end
  return passed
end

local first, mode = 1, "comments"
if arg[1] == "--undef" or arg[1] == "--endif" then
  first, mode = 2, arg[1]
end
local passed = true
for index = first, #arg do
  passed = lint(arg[index], mode) and passed
end
os.exit(passed and 0 or 1)
