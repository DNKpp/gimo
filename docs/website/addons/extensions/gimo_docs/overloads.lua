--          Copyright Dominic (DNKpp) Koepke 2026.
-- Distributed under the Boost Software License, Version 1.0.
--    (See accompanying file LICENSE_1_0.txt or copy at
--          https://www.boost.org/LICENSE_1_0.txt)

-- Lists overloads in the order of their declaration, as their descriptions may build on each other.
-- MrDocs lists them in a different order.
--
-- Migration, as soon as MrDocs lists them in the order of their declaration:
-- 1. Remove this file and its `require` from `init.lua`.
-- 2. Check, that the page of `gimo::and_map_as` still begins with the overload for templates.

local common = require("common")

mrdocs.register_transform("gimo-sort-overloads", function(ctx)
    for _, symbol in ipairs(ctx.corpus.symbols) do
        if symbol.kind == "overloads" then
            local members = common.to_plain(symbol.members)
            local lines = {}
            for _, id in ipairs(members) do
                local location = common.location_of(ctx.corpus.get(id))
                lines[id] = location and location.lineNumber or 0
            end
            table.sort(members, function(lhs, rhs) return lines[lhs] < lines[rhs] end)
            symbol.members = members
        end
    end
end)
