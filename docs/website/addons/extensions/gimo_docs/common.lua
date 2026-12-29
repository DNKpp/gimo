--          Copyright Dominic (DNKpp) Koepke 2026.
-- Distributed under the Boost Software License, Version 1.0.
--    (See accompanying file LICENSE_1_0.txt or copy at
--          https://www.boost.org/LICENSE_1_0.txt)

-- Helpers, which are shared by the features.
--
-- Migration: Nothing to do. Remove helpers, which aren't used anymore, after a feature has been removed.

local M = {}

local file_lines = {}

function M.lines_of(path)
    if not file_lines[path] then
        local file = io.open(path, "r") or error("can not open file: " .. path)
        local lines = {}
        for line in file:lines() do
            lines[#lines + 1] = line
        end
        file:close()
        file_lines[path] = lines
    end
    return file_lines[path]
end

function M.has_path(location)
    return location and #(location.sourcePath or "") > 0
end

-- Yields nil for symbols without a location in the sources (e.g., namespaces).
function M.location_of(symbol)
    local info = symbol.loc or {}
    if M.has_path(info.defLoc) then
        return info.defLoc
    end
    local declaration = info.loc and info.loc[1]
    return M.has_path(declaration) and declaration or nil
end

-- Returns the lines of the doc-comment, which directly precedes the declaration.
function M.comment_of(config, symbol)
    local location = M.location_of(symbol)
    if not location then
        return {}
    end

    local lines = M.lines_of(config.sourceRoot .. "/" .. location.sourcePath)
    local last = math.tointeger(location.lineNumber) - 1
    -- The location doesn't include leading attributes.
    while lines[last] and lines[last]:match("^%s*%[%[.*%]%]%s*$") do
        last = last - 1
    end
    -- For qualified specializations (e.g., `struct gimo::traits<T>`), it doesn't include the template head, too.
    local head = last
    while symbol.kind == "record" and lines[head] and lines[head]:match("%S") and not lines[head]:match("%*/%s*$") do
        if lines[head]:match("^%s*template%s*<") then
            last = head - 1
            break
        end
        head = head - 1
    end
    if not lines[last] or not lines[last]:match("%*/%s*$") then
        return {}
    end

    local first = last
    while lines[first] and not lines[first]:match("^%s*/%*%*") do
        if not lines[first]:match("^%s*%*") then
            return {}
        end
        first = first - 1
    end
    return table.move(lines, first, last, 1, {})
end

-- Existing blocks are proxies, which can not be assigned again. So, they must be converted to plain tables.
function M.to_plain(value)
    if type(value) ~= "table" and type(value) ~= "userdata" then
        return value
    end

    local result = {}
    if value[1] ~= nil then
        while value[#result + 1] ~= nil do
            result[#result + 1] = M.to_plain(value[#result + 1])
        end
        return result
    end
    for key, element in pairs(value) do
        if type(key) == "string" and key ~= "$meta" and type(element) ~= "function" then
            result[key] = M.to_plain(element)
        end
    end
    return result
end

function M.text_of(node)
    local text = node.literal or ""
    for _, key in ipairs({ "children", "blocks", "items" }) do
        for _, child in ipairs(node[key] or {}) do
            text = text .. M.text_of(child)
        end
    end
    return text
end

function M.url_of(corpus, symbol)
    local parts = {}
    while symbol and symbol.parent do
        table.insert(parts, 1, symbol.anchor)
        symbol = corpus.get(symbol.parent)
    end
    return table.concat(parts, "/") .. ".md"
end

M.categories = {
    { kind = "record", title = "Types" },
    { kind = "enum", title = "Enums" },
    { kind = "typedef", title = "Type Aliases" },
    { kind = "concept", title = "Concepts" },
    { kind = "function", title = "Functions" },
    { kind = "variable", title = "Variables" }
}

function M.is_documented_entity(symbol)
    return symbol.name and symbol.extraction == "regular" and symbol.kind ~= "overloads"
end

return M
