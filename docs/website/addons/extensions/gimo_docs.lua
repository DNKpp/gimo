--          Copyright Dominic (DNKpp) Koepke 2026.
-- Distributed under the Boost Software License, Version 1.0.
--    (See accompanying file LICENSE_1_0.txt or copy at
--          https://www.boost.org/LICENSE_1_0.txt)

-- Extends MrDocs by the doxygen commands `\snippet`, `\defgroup` and `\ingroup` and writes the overview and navigation of the reference.
-- MrDocs drops these commands without any trace in the corpus, so they are read from the comments in the source files.

local file_lines = {}

local function lines_of(path)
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

local function has_path(location)
    return location and #(location.sourcePath or "") > 0
end

-- Yields nil for symbols without a location in the sources (e.g., namespaces).
local function location_of(symbol)
    local info = symbol.loc or {}
    if has_path(info.defLoc) then
        return info.defLoc
    end
    local declaration = info.loc and info.loc[1]
    return has_path(declaration) and declaration or nil
end

-- Returns the lines of the doc-comment, which directly precedes the declaration.
local function comment_of(config, symbol)
    local location = location_of(symbol)
    if not location then
        return {}
    end

    local lines = lines_of(config.sourceRoot .. "/" .. location.sourcePath)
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
local function to_plain(value)
    if type(value) ~= "table" and type(value) ~= "userdata" then
        return value
    end

    local result = {}
    if value[1] ~= nil then
        while value[#result + 1] ~= nil do
            result[#result + 1] = to_plain(value[#result + 1])
        end
        return result
    end
    for key, element in pairs(value) do
        if type(key) == "string" and key ~= "$meta" and type(element) ~= "function" then
            result[key] = to_plain(element)
        end
    end
    return result
end

local function text_of(node)
    local text = node.literal or ""
    for _, key in ipairs({ "children", "blocks", "items" }) do
        for _, child in ipairs(node[key] or {}) do
            text = text .. text_of(child)
        end
    end
    return text
end

-- Reduces the text to its letters and digits, so that the raw comment is comparable to the parsed one.
local function normalize(text)
    return (text:gsub("[^%w]", ""))
end

-- Paths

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

-- MrDocs reports the paths as spelled by the include directives (e.g., `gimo/algorithm/../concepts.hpp`).
-- Obsolete, as soon as https://github.com/cppalliance/mrdocs/pull/1318 is released.
mrdocs.register_transform("gimo-normalize-paths", function(ctx)
    local function normalize_location(location)
        if has_path(location) then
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

-- Overloads

-- Lists overloads in the order of their declaration, as their descriptions may build on each other.
mrdocs.register_transform("gimo-sort-overloads", function(ctx)
    for _, symbol in ipairs(ctx.corpus.symbols) do
        if symbol.kind == "overloads" then
            local members = to_plain(symbol.members)
            local lines = {}
            for _, id in ipairs(members) do
                local location = location_of(ctx.corpus.get(id))
                lines[id] = location and location.lineNumber or 0
            end
            table.sort(members, function(lhs, rhs) return lines[lhs] < lines[rhs] end)
            symbol.members = members
        end
    end
end)

-- Snippets

local function load_snippet(directory, file, name)
    local marker = "//! [" .. name .. "]"
    local body, indent
    for _, line in ipairs(lines_of(directory .. "/" .. file)) do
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
            and snippets_of(comment_of(ctx.config, symbol)) or {}
        if #snippets > 0 then
            local blocks = to_plain(symbol.doc.document or {})
            for _, snippet in ipairs(snippets) do
                local position
                for i, block in ipairs(blocks) do
                    if block.kind ~= "code" and ends_with(normalize(text_of(block)), snippet.after) then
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

-- Groups

local function url_of(corpus, symbol)
    local parts = {}
    while symbol and symbol.parent do
        table.insert(parts, 1, symbol.anchor)
        symbol = corpus.get(symbol.parent)
    end
    return table.concat(parts, "/") .. ".md"
end

local function collect_groups(ctx)
    local groups = {}
    local function group(id)
        groups[id] = groups[id] or { id = id, title = id, brief = "", members = {} }
        return groups[id]
    end

    local paths = {}
    for _, symbol in ipairs(ctx.corpus.symbols) do
        if symbol.name and symbol.extraction == "regular" and symbol.kind ~= "overloads" then
            local location = location_of(symbol)
            if location then
                paths[ctx.config.sourceRoot .. "/" .. location.sourcePath] = true
            end
            for _, line in ipairs(comment_of(ctx.config, symbol)) do
                local id = line:match("\\ingroup%s+(%S+)")
                if id then
                    table.insert(group(id).members, symbol)
                end
            end
        end
    end

    for path in pairs(paths) do
        -- The commands of a comment may appear in any order.
        local id, title, brief, parent
        for _, line in ipairs(lines_of(path)) do
            if line:match("/%*%*") then
                id, title, brief, parent = nil, nil, nil, nil
            end
            if line:match("\\defgroup") then
                id, title = line:match("\\defgroup%s+(%S+)%s+(.-)%s*$")
            end
            brief = line:match("\\brief%s+(.-)%s*$") or brief
            parent = line:match("\\ingroup%s+(%S+)") or parent
            if id and line:match("%*/") then
                group(id).title = title
                group(id).brief = brief or ""
                group(id).parent = parent
                id = nil
            end
        end
    end

    return groups
end

local categories = {
    { kind = "record", title = "Types" },
    { kind = "enum", title = "Enums" },
    { kind = "typedef", title = "Type Aliases" },
    { kind = "concept", title = "Concepts" },
    { kind = "function", title = "Functions" },
    { kind = "variable", title = "Variables" }
}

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

-- Yields links to the category tags, which are used by the given specialization of `gimo::traits`.
local function categories_of(ctx, symbol)
    local location = location_of(symbol)
    local lines = lines_of(ctx.config.sourceRoot .. "/" .. location.sourcePath)
    local links = {}
    local found = false
    for i = math.tointeger(location.lineNumber), #lines do
        found = found or lines[i]:match("using category =") ~= nil
        if found then
            for name in lines[i]:gmatch("gimo::category::([%w_]+)") do
                links[#links + 1] = "[<code>" .. name .. "</code>](" .. url_of(ctx.corpus, ctx.corpus.lookup("gimo::category::" .. name)) .. ")"
            end
            if lines[i]:match(";") then
                break
            end
        end
    end
    table.sort(links)
    return table.concat(links, ", ")
end

local function render_integration(ctx, group)
    table.sort(group.members, function(lhs, rhs)
        return location_of(lhs).sourcePath < location_of(rhs).sourcePath
    end)
    local page = { "# " .. group.title .. "\n\n" .. group.brief .. "\n\n| Description | Header | Category |\n|---|---|---|" }
    for _, symbol in ipairs(group.members) do
        page[#page + 1] = "| <a href=\"" .. url_of(ctx.corpus, symbol) .. "\">" .. inline_html(symbol.doc.brief) .. "</a>"
            .. " | `<" .. location_of(symbol).sourcePath:gsub("^include/", "") .. ">` | " .. categories_of(ctx, symbol) .. " |"
    end
    return table.concat(page, "\n") .. "\n"
end

-- Hidden friends are reported as members of the namespace. Those without a doc-comment are just details of their class.
local function is_internal_friend(symbol)
    local location = location_of(symbol)
    return symbol.hiddenFriendOf and not (location and location.documented)
end

-- Writes the overview page and the navigation of the reference.
mrdocs.register_generator("gimo-reference", function(ctx)
    local corpus = ctx.corpus
    local root = corpus.lookup("gimo")
    local overload_sets = {}
    for _, symbol in ipairs(corpus.symbols) do
        if symbol.kind == "overloads" then
            for _, member in ipairs(symbol.members) do
                overload_sets[type(member) == "string" and member or member.id] = symbol
            end
        end
    end

    local page = { "# Reference" }
    local navigation = { "* [Overview](index.md)" }
    local listed = {}
    local function add_section(title, symbols, overview)
        table.sort(symbols, function(lhs, rhs)
            if lhs.name ~= rhs.name then
                return lhs.name < rhs.name
            end
            return location_of(lhs).lineNumber < location_of(rhs).lineNumber
        end)

        -- Overloads share a single entry, which contains the briefs of all of them.
        local entries = {}
        local entry_of = {}
        for _, symbol in ipairs(symbols) do
            local target = overload_sets[symbol.id] or symbol
            if not listed[target.id] then
                listed[target.id] = true
                entry_of[target.id] = { name = symbol.name, url = url_of(corpus, target), briefs = {} }
                entries[#entries + 1] = entry_of[target.id]
            end
            local entry = entry_of[target.id]
            local brief = symbol.doc and symbol.doc.brief and text_of(symbol.doc.brief) or ""
            if entry and #brief > 0 and brief ~= entry.briefs[#entry.briefs] then
                table.insert(entry.briefs, brief)
            end
        end

        if #entries > 0 then
            navigation[#navigation + 1] = "* " .. title
            if overview then
                navigation[#navigation + 1] = "    * [Overview](" .. url_of(corpus, overview) .. ")"
            end
            page[#page + 1] = "\n## " .. title .. "\n\n| Name | Description |\n|---|---|"
            for _, entry in ipairs(entries) do
                navigation[#navigation + 1] = "    * [" .. entry.name .. "](" .. entry.url .. ")"
                page[#page + 1] = "| [<code>" .. entry.name:gsub("|", "&#124;") .. "</code>](" .. entry.url .. ") | " .. table.concat(entry.briefs, "<br>") .. " |"
            end
        end
    end

    local groups = {}
    local integrations = {}
    for id, group in pairs(collect_groups(ctx)) do
        if group.parent == "INTEGRATION" then
            integrations[#integrations + 1] = group
        elseif id ~= "INTEGRATION" then
            groups[#groups + 1] = group
        end
    end
    local function by_title(lhs, rhs)
        return lhs.title < rhs.title
    end
    table.sort(groups, by_title)
    table.sort(integrations, by_title)
    for _, group in ipairs(groups) do
        add_section(group.title:sub(1, 1):upper() .. group.title:sub(2) .. "s", group.members)
    end

    local tags = {}
    local tag_namespace = corpus.lookup("gimo::category")
    for _, symbol in ipairs(corpus.symbols) do
        if symbol.parent == tag_namespace.id and symbol.kind == "record" and symbol.extraction == "regular" then
            tags[#tags + 1] = symbol
        end
    end
    add_section("Categories", tags, tag_namespace)

    navigation[#navigation + 1] = "* Integrations"
    page[#page + 1] = "\n## Integrations\n\n| Library | Description |\n|---|---|"
    for _, group in ipairs(integrations) do
        local path = group.id:lower():gsub("_", "-") .. ".md"
        ctx.output.write(path, render_integration(ctx, group))
        navigation[#navigation + 1] = "    * [" .. group.title .. "](" .. path .. ")"
        page[#page + 1] = "| [" .. group.title .. "](" .. path .. ") | " .. group.brief .. " |"
    end

    for _, category in ipairs(categories) do
        local symbols = {}
        for _, symbol in ipairs(corpus.symbols) do
            if symbol.parent == root.id and symbol.kind == category.kind and symbol.extraction == "regular" and symbol.name
                and not (symbol.template and #(symbol.template.args or {}) > 0) and not is_internal_friend(symbol) then
                symbols[#symbols + 1] = symbol
            end
        end
        add_section(category.title, symbols)
    end

    ctx.output.write("index.md", table.concat(page, "\n") .. "\n")
    ctx.output.write("SUMMARY.md", table.concat(navigation, "\n") .. "\n")
end)
