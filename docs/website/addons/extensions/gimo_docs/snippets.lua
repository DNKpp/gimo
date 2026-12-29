--          Copyright Dominic (DNKpp) Koepke 2026.
-- Distributed under the Boost Software License, Version 1.0.
--    (See accompanying file LICENSE_1_0.txt or copy at
--          https://www.boost.org/LICENSE_1_0.txt)

-- Adds support for the `\snippet` command, which inserts a part of the (compiled) examples.
-- MrDocs drops the command without any trace in the corpus, so it's read from the comments in the source files.
--
-- Migration, as soon as MrDocs supports `\snippet`:
-- 1. Remove this file and its `require` from `init.lua`.
-- 2. Remove `transform-options.gimo-snippets` from `mrdocs.yml.in` and configure the directory of the examples as MrDocs requires it.
-- 3. Check, that the examples are still present (e.g., on the page of `gimo::and_map`) and that a missing snippet fails the build.
-- The comments in the headers don't have to be changed.

local common = require("common")

-- Reduces the text to its letters and digits, so that the raw comment is comparable to the parsed one.
local function normalize(text)
    return (text:gsub("[^%w]", ""))
end

local function load_snippet(directory, file, name)
    local marker = "//! [" .. name .. "]"
    local body, indent
    for _, line in ipairs(common.lines_of(directory .. "/" .. file)) do
        if line:find(marker, 1, true) then
            if body then
                for i, text in ipairs(body) do
                    body[i] = text:sub((indent or 0) + 1)
                end
                return table.concat(body, "\n")
            end
            body = {}
        elseif body then
            body[#body + 1] = line
            if line:match("%S") then
                local width = #line:match("^%s*")
                indent = math.min(indent or width, width)
            end
        end
    end
    error("snippet `" .. name .. "` not found in: " .. file)
end

-- Yields each snippet together with the text line it follows.
local function snippets_of(comment)
    local result = {}
    local previous = ""
    for _, line in ipairs(comment) do
        local file, name = line:match("^%s*%*%s*\\snippet%s+(%S+)%s+(.-)%s*$")
        if file then
            result[#result + 1] = { file = file, name = name, after = previous }
        else
            local text = normalize(line:gsub("\\%a+", ""))
            if #text > 0 then
                previous = text
            end
        end
    end
    return result
end

local function ends_with(text, suffix)
    return #suffix > 0 and text:sub(-#suffix) == suffix
end

mrdocs.register_transform("gimo-snippets", function(ctx)
    local count = 0
    for _, symbol in ipairs(ctx.corpus.symbols) do
        -- An overload set just refers to the location of its first member.
        local snippets = symbol.doc and symbol.kind ~= "overloads"
            and snippets_of(common.comment_of(ctx.config, symbol)) or {}
        if #snippets > 0 then
            local blocks = common.to_plain(symbol.doc.document or {})
            for _, snippet in ipairs(snippets) do
                local position
                for i, block in ipairs(blocks) do
                    if block.kind ~= "code" and ends_with(normalize(common.text_of(block)), snippet.after) then
                        position = i + 1
                    end
                end
                if not position then
                    error("`" .. symbol.name .. "`: snippet `" .. snippet.name .. "` must follow the end of a paragraph")
                end
                while blocks[position] and blocks[position].kind == "code" do
                    position = position + 1
                end
                table.insert(blocks, position, {
                    kind = "code",
                    literal = load_snippet(ctx.params.source, snippet.file, snippet.name)
                })
                count = count + 1
            end
            symbol.doc.document = blocks
        end
    end
    ctx.report.info("Inserted " .. count .. " snippets")
end)
