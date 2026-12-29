--          Copyright Dominic (DNKpp) Koepke 2026.
-- Distributed under the Boost Software License, Version 1.0.
--    (See accompanying file LICENSE_1_0.txt or copy at
--          https://www.boost.org/LICENSE_1_0.txt)

-- Normalizes the paths of the source files.
-- MrDocs reports them as spelled by the include directives (e.g., `gimo/algorithm/../concepts.hpp`).
--
-- Migration, as soon as MrDocs normalizes them itself (https://github.com/cppalliance/mrdocs/pull/1318):
-- 1. Remove this file and its `require` from `init.lua`.
-- 2. Check, that the pages still state `Declared in <gimo/concepts.hpp>` (e.g., the one of `gimo::rebind_error_t`).

local common = require("common")

local function normalize_path(path)
    local parts = {}
    for part in path:gmatch("[^/]+") do
        if part == ".." and #parts > 0 and parts[#parts] ~= ".." then
            table.remove(parts)
        elseif part ~= "." then
            parts[#parts + 1] = part
        end
    end
    return (path:sub(1, 1) == "/" and "/" or "") .. table.concat(parts, "/")
end

mrdocs.register_transform("gimo-normalize-paths", function(ctx)
    local function normalize_location(location)
        if common.has_path(location) then
            location.shortPath = normalize_path(location.shortPath)
            location.sourcePath = normalize_path(location.sourcePath)
        end
    end

    for _, symbol in ipairs(ctx.corpus.symbols) do
        local info = symbol.loc or {}
        normalize_location(info.defLoc)
        for _, location in ipairs(info.loc or {}) do
            normalize_location(location)
        end
    end
end)
