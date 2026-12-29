--          Copyright Dominic (DNKpp) Koepke 2026.
-- Distributed under the Boost Software License, Version 1.0.
--    (See accompanying file LICENSE_1_0.txt or copy at
--          https://www.boost.org/LICENSE_1_0.txt)

-- Writes the overview page and the navigation of the reference.
--
-- Migration: MrDocs provides neither of them in a form, which is usable by Zensical, so this is most likely going to stay.
-- If MrDocs is able to generate the navigation as `SUMMARY.md` (or Zensical doesn't require it anymore), check whether it
-- still lists each overload set only once and omits the specializations of `gimo::traits`.

local common = require("common")
local groups = require("groups")
local links = require("links")

-- Hidden friends are reported as members of the namespace. Those without a doc-comment are just details of their class.
local function is_internal_friend(symbol)
    local location = common.location_of(symbol)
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
    return common.location_of(lhs).lineNumber < common.location_of(rhs).lineNumber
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
            entry_of[target.id] = { name = symbol.name, url = common.url_of(corpus, target), briefs = {} }
            entries[#entries + 1] = entry_of[target.id]
        end
        local entry = entry_of[target.id]
        local brief = symbol.doc and symbol.doc.brief and common.text_of(symbol.doc.brief) or ""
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
            navigation[#navigation + 1] = "    * [Overview](" .. common.url_of(corpus, overview) .. ")"
        end
        page[#page + 1] = "\n## " .. title .. "\n\n| Name | Description |\n|---|---|"
        for _, entry in ipairs(entries) do
            navigation[#navigation + 1] = "    * [" .. entry.name .. "](" .. entry.url .. ")"
            page[#page + 1] = "| [<code>" .. entry.name:gsub("|", "&#124;") .. "</code>](" .. entry.url .. ") | " .. table.concat(entry.briefs, "<br>") .. " |"
        end
    end

    local root_groups = groups.collect_groups(ctx)
    for _, group in ipairs(root_groups) do
        if #group.children > 0 then
            groups.write_section(ctx, group, listed)
        end
    end
    for _, group in ipairs(root_groups) do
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
        return symbol.parent == root.id and common.is_documented_entity(symbol) and not is_specialization and not is_internal_friend(symbol)
    end)
    for _, category in ipairs(common.categories) do
        add_section(category.title, filter(public_symbols, function(symbol)
            return symbol.kind == category.kind
        end))
    end

    links.link_pages(ctx)
    ctx.output.write("reference/index.md", table.concat(page, "\n") .. "\n")
    ctx.output.write("reference/SUMMARY.md", table.concat(navigation, "\n") .. "\n")
end)
