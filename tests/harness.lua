-- SPDX-License-Identifier: Unlicense

local H = {}
local function fail(message)
  error(message, 2)
end

function H.equal(actual, expected, context)
  if type(actual) == "table" and type(expected) == "table" then
    for key, value in pairs(expected) do
      H.equal(actual[key], value, context)
    end
    for key in pairs(actual) do
      assert(expected[key] ~= nil, "unexpected key " .. tostring(key))
    end
  elseif actual ~= expected then
    local function display(value)
      return type(value) == "string" and ("%q"):format(value:sub(1, 180)) or tostring(value)
    end
    fail(("expected %s, received %s%s"):format(display(expected), display(actual),
         context and (" (" .. tostring(context) .. ")") or ""))
  end
end

function H.contains(text, needle)
  assert(text:find(needle, 1, true), ("missing %q in %q"):format(needle, text:sub(-1200)))
end

function H.absent(text, needle)
  assert(not text:find(needle, 1, true), "unexpected " .. needle)
end

function H.concat(...)
  local result = {}
  for index = 1, select("#", ...) do
    local item = select(index, ...)
    if type(item) == "table" then
      for _, value in ipairs(item) do
        result[#result + 1] = value
      end
    else
      result[#result + 1] = item
    end
  end
  return result
end

function H.read(path)
  local file = assert(io.open(path, "rb"))
  local bytes = assert(file:read("*a"))
  assert(file:close())
  return bytes
end

function H.write(path, bytes)
  local file = assert(io.open(path, "wb"))
  assert(file:write(bytes))
  assert(file:close())
end

function H.copy_env(base, overrides)
  local result = {}
  for key, value in pairs(base) do
    result[key] = value
  end
  for key, value in pairs(overrides or {}) do
    result[key] = value
  end
  return result
end

function H.walk(path, name, results)
  results = results or {}
  local info = process.stat(path)
  if info and info.directory then
    for _, child in ipairs(process.list(path)) do
      local full = path .. "/" .. child
      if (type(name) == "function" and name(child)) or child == name then
        results[#results + 1] = full
      end
      H.walk(full, name, results)
    end
  end
  return results
end

function H.remove_tree(path)
  local info = process.stat(path)
  if info and info.directory then
    for _, child in ipairs(process.list(path)) do
      H.remove_tree(path .. "/" .. child)
    end
  end
  if info then
    assert(os.remove(path))
  end
end

local children = {}
function H.spawn(args, env, input, output, diagnostics)
  local pid = process.spawn(args, env, input, output, diagnostics)
  children[pid] = true
  return pid
end

function H.poll(pid)
  local status = process.wait(pid, true)
  if status ~= nil then
    children[pid] = nil
  end
  return status
end

function H.stop(pid)
  if children[pid] then
    process.kill(pid, process.SIGKILL)
    process.wait(pid)
    children[pid] = nil
  end
end

function H.wait(pid, timeout)
  local deadline = process.monotonic() + timeout
  repeat
    local status = H.poll(pid)
    if status ~= nil then
      return status
    end
    process.sleep(5)
  until process.monotonic() >= deadline
  H.stop(pid)
  fail("child process timed out")
end

function H.start_capture(directory, args, env, input)
  local files = process.mkdtemp(directory)
  local stdin_path = "/dev/null"
  if input then
    stdin_path = files .. "/stdin"
    H.write(stdin_path, input)
  end
  local stdin = process.open(stdin_path, false)
  local stdout = process.open(files .. "/stdout", true)
  local stderr = process.open(files .. "/stderr", true)
  local pid = H.spawn(args, env, stdin, stdout, stderr)
  process.close(stdin)
  process.close(stdout)
  process.close(stderr)
  return pid, files
end

function H.finish_capture(pid, files, timeout)
  local status = H.wait(pid, timeout)
  local result = {status = status, stdout = H.read(files .. "/stdout"),
                  stderr = H.read(files .. "/stderr")}
  H.remove_tree(files)
  return result
end

function H.run(directory, args, env, input, timeout)
  local pid, files = H.start_capture(directory, args, env, input)
  return H.finish_capture(pid, files, timeout or 15)
end

function H.pty(args, env, options, callback)
  local master, slave = process.openpty()
  process.terminal_size(slave, options.rows or 24, options.columns or 100,
                        options.xpixel or 0, options.ypixel or 0)
  local original = process.terminal_attributes(slave)
  local pid = H.spawn(args, env, slave, slave, slave)
  local terminal = {master = master, slave = slave, pid = pid, pending = ""}
  function terminal:read_until(fragment)
    local deadline = process.monotonic() + 8
    while not self.pending:find(fragment, 1, true) do
      local chunk = process.read_terminal(master, 50)
      if chunk then
        assert(#chunk > 0, "terminal closed: " .. self.pending:sub(-600))
        self.pending = self.pending .. chunk
      end
      assert(process.monotonic() < deadline,
             ("missing %q in terminal output %q"):format(fragment, self.pending:sub(-600)))
    end
  end
  function terminal:write(value)
    process.write(master, value)
  end
  function terminal:stop(signal)
    if signal then
      process.kill(pid, signal)
    else
      self:write("q")
    end
    self:read_until("\27[?25h")
    H.equal(H.wait(pid, 8), 0)
    H.equal(process.terminal_attributes(slave), original)
  end
  local ok, reason = xpcall(callback, debug.traceback, terminal)
  H.stop(pid)
  process.close(master)
  process.close(slave)
  assert(ok, reason)
end

function H.check_output(result, status)
  for _, marker in ipairs({"Sanitizer", "runtime error:", "CRITICAL"}) do
    H.absent(result.stderr, marker)
  end
  H.equal(result.status, status or 0, result.stderr:sub(-1000))
  return result
end

function H.cleanup()
  for pid in pairs(children) do
    H.stop(pid)
  end
end

return H
