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

local categories = {
    { kind = "record", title = "Types" },
    { kind = "enum", title = "Enums" },
    { kind = "typedef", title = "Type Aliases" },
    { kind = "concept", title = "Concepts" },
    { kind = "function", title = "Functions" },
    { kind = "variable", title = "Variables" }
}

local function is_documented_entity(symbol)
    return symbol.name and symbol.extraction == "regular" and symbol.kind ~= "overloads"
end

-- Assigns the symbols to their groups and yields the paths of all visited source files.
local function collect_group_members(ctx, group_of)
    local paths = {}
    for _, symbol in ipairs(ctx.corpus.symbols) do
        local location = is_documented_entity(symbol) and location_of(symbol)
        if location then
            paths[ctx.config.sourceRoot .. "/" .. location.sourcePath] = true
            for _, line in ipairs(comment_of(ctx.config, symbol)) do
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
    for _, line in ipairs(lines_of(path)) do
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
local function collect_groups(ctx)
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
    return "../reference/" .. url_of(ctx.corpus, symbol)
end

-- Links the names of symbols, which are written as code. Already existing links are kept.
local function link_names(ctx, text, reference)
    return (text:gsub("(%[?)`([%w_:]+)`", function(bracket, name)
        local symbol = bracket == "" and ctx.corpus.lookup("gimo::" .. name:gsub("^gimo::", ""))
        return symbol and symbol.extraction == "regular"
            and "[`" .. name .. "`](" .. reference .. url_of(ctx.corpus, symbol) .. ")" or nil
    end))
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
        result[#result + 1] = indent .. link_names(ctx, line, "../reference/")
    end
    return table.concat(result, "\n")
end

-- Yields the name including the template arguments of specializations, as printed by MrDocs on the page of the symbol.
local function full_name_of(ctx, symbol)
    for _, line in ipairs(lines_of(ctx.outputPath .. "/reference/" .. url_of(ctx.corpus, symbol))) do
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

    for _, category in ipairs(categories) do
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
local function write_section(ctx, root, listed)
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

-- Links the symbols within the handwritten pages.
local function link_pages(ctx)
    for _, page in ipairs(ctx.params.pages) do
        local _, depth = page:gsub("/", "")
        local reference = ("../"):rep(depth) .. "reference/"
        local lines = {}
        local is_code = false
        for i, line in ipairs(lines_of(ctx.outputPath .. "/" .. page)) do
            is_code = is_code ~= (line:match("^%s*```") ~= nil)
            lines[i] = is_code and line or link_names(ctx, line, reference)
        end
        ctx.output.write(page, table.concat(lines, "\n") .. "\n")
    end
end

-- Reference

-- Hidden friends are reported as members of the namespace. Those without a doc-comment are just details of their class.
local function is_internal_friend(symbol)
    local location = location_of(symbol)
    return symbol.hiddenFriendOf and not (location and location.documented)
end

local function filter(symbols, predicate)
    local result = {}
    for _, symbol in ipairs(symbols) do
        if predicate(symbol) then
            result[#result + 1] = symbol
        end
    end
    return result
end

-- Maps the overloads to the set they belong to.
local function collect_overload_sets(corpus)
    local result = {}
    for _, symbol in ipairs(corpus.symbols) do
        for _, id in ipairs(symbol.kind == "overloads" and symbol.members or {}) do
            result[id] = symbol
        end
    end
    return result
end

local function by_name_and_line(lhs, rhs)
    if lhs.name ~= rhs.name then
        return lhs.name < rhs.name
    end
    return location_of(lhs).lineNumber < location_of(rhs).lineNumber
end

-- Overloads share a single entry, which contains the briefs of all of them. Already listed symbols are skipped.
local function collect_entries(corpus, symbols, overload_sets, listed)
    table.sort(symbols, by_name_and_line)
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
    return entries
end

-- Writes the overview page and the navigation of the reference. Groups, which contain other groups, get their own section.
mrdocs.register_generator("gimo-reference", function(ctx)
    local corpus = ctx.corpus
    local overload_sets = collect_overload_sets(corpus)
    local page = { "# Reference" }
    local navigation = { "* [Overview](index.md)", "* [Differences to the Standard Library](differences.md)" }
    local listed = {}
    local function add_section(title, symbols, overview)
        local entries = collect_entries(corpus, symbols, overload_sets, listed)
        if #entries == 0 then
            return
        end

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

    local groups = collect_groups(ctx)
    for _, group in ipairs(groups) do
        if #group.children > 0 then
            write_section(ctx, group, listed)
        end
    end
    for _, group in ipairs(groups) do
        if #group.children == 0 then
            add_section(group.title, group.members)
        end
    end

    local tag_namespace = corpus.lookup("gimo::category")
    add_section("Categories", filter(corpus.symbols, function(symbol)
        return symbol.parent == tag_namespace.id and symbol.kind == "record" and symbol.extraction == "regular"
    end), tag_namespace)

    local root = corpus.lookup("gimo")
    local public_symbols = filter(corpus.symbols, function(symbol)
        local is_specialization = symbol.template and #(symbol.template.args or {}) > 0
        return symbol.parent == root.id and is_documented_entity(symbol) and not is_specialization and not is_internal_friend(symbol)
    end)
    for _, category in ipairs(categories) do
        add_section(category.title, filter(public_symbols, function(symbol)
            return symbol.kind == category.kind
        end))
    end

    link_pages(ctx)
    ctx.output.write("reference/index.md", table.concat(page, "\n") .. "\n")
    ctx.output.write("reference/SUMMARY.md", table.concat(navigation, "\n") .. "\n")
end)
