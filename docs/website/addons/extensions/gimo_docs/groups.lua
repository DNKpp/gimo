--          Copyright Dominic (DNKpp) Koepke 2026.
-- Distributed under the Boost Software License, Version 1.0.
--    (See accompanying file LICENSE_1_0.txt or copy at
--          https://www.boost.org/LICENSE_1_0.txt)

-- Adds support for the `\defgroup` and `\ingroup` commands and generates the pages of nested groups (e.g., the integrations).
-- MrDocs drops the commands without any trace in the corpus, so they are read from the comments in the source files.
--
-- Migration, as soon as MrDocs supports groups (https://github.com/cppalliance/mrdocs/issues/1344):
-- 1. Remove everything, which reads the comments. `collect_groups` should obtain the groups from the corpus instead.
-- 2. If MrDocs also generates suitable pages for the groups, remove `write_section` and everything it uses.
--    The navigation in `reference.lua` must then link to these pages.
-- 3. `reference.lua` uses `collect_groups` for the sections of the overview, so adjust it, if the structure of the groups changes.
-- 4. Check, that the section `Algorithms` and all integrations are still complete.
-- The comments in the headers don't have to be changed.

local common = require("common")
local links = require("links")

local M = {}

-- Assigns the symbols to their groups and yields the paths of all visited source files.
local function collect_group_members(ctx, group_of)
    local paths = {}
    for _, symbol in ipairs(ctx.corpus.symbols) do
        local location = common.is_documented_entity(symbol) and common.location_of(symbol)
        if location then
            paths[ctx.config.sourceRoot .. "/" .. location.sourcePath] = true
            for _, line in ipairs(common.comment_of(ctx.config, symbol)) do
                local id = line:match("\\ingroup%s+(%S+)")
                if id then
                    table.insert(group_of(id).members, symbol)
                end
            end
        end
    end
    return paths
end

-- Yields the id and the properties, if the given doc-comment defines a group. The commands may appear in any order.
local function parse_group_definition(comment)
    local id
    local definition = { brief = "", details = {} }
    for _, line in ipairs(comment) do
        local command, argument = line:match("^%s*%*%s*\\(%a+)%s+(.-)%s*$")
        if command == "defgroup" then
            id, definition.title = argument:match("^(%S+)%s+(.*)$")
        elseif command == "brief" then
            definition.brief = argument
        elseif command == "ingroup" then
            definition.parent = argument
        else
            table.insert(definition.details, line:match("^%s*%*%s?(.-)%s*$"))
        end
    end
    return id, definition
end

local function collect_group_definitions(path, group_of)
    local comment
    for _, line in ipairs(common.lines_of(path)) do
        if line:match("/%*%*") then
            comment = {}
        elseif comment and line:match("%*/") then
            local id, definition = parse_group_definition(comment)
            if id then
                for key, value in pairs(definition) do
                    group_of(id)[key] = value
                end
            end
            comment = nil
        elseif comment then
            comment[#comment + 1] = line
        end
    end
end

local function by_title(lhs, rhs)
    return lhs.title < rhs.title
end

-- Yields all groups, which are not part of another one. Each one may contain symbols and further groups.
function M.collect_groups(ctx)
    local groups = {}
    local function group_of(id)
        groups[id] = groups[id] or { id = id, title = id, brief = "", details = {}, members = {}, children = {} }
        return groups[id]
    end

    for path in pairs(collect_group_members(ctx, group_of)) do
        collect_group_definitions(path, group_of)
    end

    local roots = {}
    for _, group in pairs(groups) do
        local siblings = roots
        if group.parent then
            siblings = (groups[group.parent] or error("unknown group: " .. group.parent)).children
        end
        table.insert(siblings, group)
    end
    for _, group in pairs(groups) do
        table.sort(group.children, by_title)
    end
    table.sort(roots, by_title)
    return roots
end

local function escape(text)
    return (text:gsub("&", "&amp;"):gsub("<", "&lt;"):gsub(">", "&gt;"))
end

-- Renders the inline elements of a doc-comment.
local function inline_html(node)
    local text = node.literal and escape(node.literal) or ""
    for _, child in ipairs(node.children or {}) do
        text = text .. inline_html(child)
    end
    return node.kind == "code" and "<code>" .. text .. "</code>" or text
end

-- The pages of the groups are located next to the reference.
local function reference_url_of(ctx, symbol)
    return "../reference/" .. common.url_of(ctx.corpus, symbol)
end

-- MrDocs doesn't parse the comments of groups. They are already markdown, except for some commands and the links to symbols.
local function group_text(ctx, lines)
    local result = {}
    local indent = ""
    for _, line in ipairs(lines) do
        local kind, text = line:match("^\\(%a+)%s*(.*)$")
        if kind == "note" or kind == "warning" then
            result[#result + 1] = "\n!!! " .. kind .. "\n"
            indent, line = "    ", text
        elseif kind == "details" then
            indent, line = "", "\n" .. text
        elseif line == "" then
            indent = ""
        end
        result[#result + 1] = indent .. links.link_names(ctx, line, "../reference/")
    end
    return table.concat(result, "\n")
end

-- Yields the name including the template arguments of specializations, as printed by MrDocs on the page of the symbol.
local function full_name_of(ctx, symbol)
    for _, line in ipairs(common.lines_of(ctx.outputPath .. "/reference/" .. common.url_of(ctx.corpus, symbol))) do
        local name = line:match("^# <code>gimo::(.+)</code>$")
        if name then
            return name
        end
    end
    error("missing page of: " .. symbol.name)
end

-- Follows the structure of the pages, which are generated by MrDocs.
local function render_group(ctx, group, path_of)
    local page = { "# " .. group.title .. "\n", group_text(ctx, { group.brief, "", table.unpack(group.details) }) }
    local function add_table(title, rows)
        if #rows > 0 then
            table.sort(rows, function(lhs, rhs) return lhs.name < rhs.name end)
            page[#page + 1] = "\n## " .. title .. "\n\n| Name | Description |\n|---|---|"
            for _, row in ipairs(rows) do
                page[#page + 1] = "| <a href=\"" .. row.url .. "\">" .. row.name .. "</a> | " .. row.brief .. " |"
            end
        end
    end

    local children = {}
    for _, child in ipairs(group.children) do
        children[#children + 1] = { name = child.title, url = path_of(child), brief = group_text(ctx, { child.brief }) }
    end
    add_table("Groups", children)

    for _, category in ipairs(common.categories) do
        local members = {}
        for _, symbol in ipairs(group.members) do
            if symbol.kind == category.kind then
                members[#members + 1] = {
                    name = "<code>" .. full_name_of(ctx, symbol):gsub("|", "&#124;") .. "</code>",
                    url = reference_url_of(ctx, symbol),
                    brief = inline_html(symbol.doc.brief)
                }
            end
        end
        add_table(category.title, members)
    end
    return table.concat(page, "\n") .. "\n"
end

-- Writes a group and all groups it contains as a dedicated section. All contained symbols are added to `listed`.
function M.write_section(ctx, root, listed)
    local directory = root.id:lower() .. "/"
    local function path_of(group)
        return group == root and "index.md" or group.id:lower():gsub("_", "-") .. ".md"
    end

    local navigation = {}
    local function visit(group, indent)
        ctx.output.write(directory .. path_of(group), render_group(ctx, group, path_of))
        for _, symbol in ipairs(group.members) do
            listed[symbol.id] = true
        end

        local child_indent = indent
        if group == root or #group.children > 0 then
            if group ~= root then
                navigation[#navigation + 1] = indent .. "* " .. group.title
                child_indent = indent .. "    "
            end
            navigation[#navigation + 1] = child_indent .. "* [Overview](" .. path_of(group) .. ")"
        else
            navigation[#navigation + 1] = indent .. "* [" .. group.title .. "](" .. path_of(group) .. ")"
        end
        for _, child in ipairs(group.children) do
            visit(child, child_indent)
        end
    end
    visit(root, "")
    ctx.output.write(directory .. "SUMMARY.md", table.concat(navigation, "\n") .. "\n")
end

return M
