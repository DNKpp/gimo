--          Copyright Dominic (DNKpp) Koepke 2026.
-- Distributed under the Boost Software License, Version 1.0.
--    (See accompanying file LICENSE_1_0.txt or copy at
--          https://www.boost.org/LICENSE_1_0.txt)

-- Links the names of symbols, which are written as code (e.g., `and_map`), within the handwritten pages and the descriptions of groups.
-- For the comments of symbols, that's done by the template `addons/generator/md/partials/doc/inline/code.md.hbs`.
--
-- Migration: The handwritten pages are unknown to MrDocs, so this is most likely going to stay.
-- If MrDocs links such names within comments itself, the mentioned template can be removed.

local common = require("common")

local M = {}

-- Links the names of symbols, which are written as code. Already existing links are kept.
function M.link_names(ctx, text, reference)
    return (text:gsub("(%[?)`([%w_:]+)`", function(bracket, name)
        local symbol = bracket == "" and ctx.corpus.lookup("gimo::" .. name:gsub("^gimo::", ""))
        return symbol and symbol.extraction == "regular"
            and "[`" .. name .. "`](" .. reference .. common.url_of(ctx.corpus, symbol) .. ")" or nil
    end))
end

-- Links the symbols within the handwritten pages.
function M.link_pages(ctx)
    for _, page in ipairs(ctx.params.pages) do
        local _, depth = page:gsub("/", "")
        local reference = ("../"):rep(depth) .. "reference/"
        local lines = {}
        local is_code = false
        for i, line in ipairs(common.lines_of(ctx.outputPath .. "/" .. page)) do
            is_code = is_code ~= (line:match("^%s*```") ~= nil)
            lines[i] = is_code and line or M.link_names(ctx, line, reference)
        end
        ctx.output.write(page, table.concat(lines, "\n") .. "\n")
    end
end

return M
