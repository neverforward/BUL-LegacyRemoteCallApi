#include "gtest/gtest.h"

#include <string>
#include <vector>

#include "DocumentFixture.h"
#include "bul/Theme.h"
#include "bul/Widget.h"
#include "script/ScriptUi.h"

namespace {

using bul::script::Event;

[[nodiscard]] bul::script::Window buildWithEvents(std::string_view document, std::vector<Event>& events) {
    return fixture::build(document, [&events](Event const& event) { events.push_back(event); });
}

} // namespace

TEST(ScriptUi, BuildsTheDocumentedShapes) {
    auto const window = fixture::build(R"({
        "root": {"type": "column", "gap": 4, "children": [
            {"type": "label", "id": "title", "text": "Settings", "size": 1.4},
            {"type": "row", "gap": 2, "children": [
                {"type": "button", "id": "ok", "text": "OK"},
                {"type": "button", "id": "cancel", "text": "Cancel", "variant": "secondary"}
            ]},
            {"type": "checkbox", "id": "remember", "text": "Remember", "checked": true}
        ]}
    })");
    ASSERT_TRUE(window.ok()) << window.error;

    auto* const title = dynamic_cast<bul::Label*>(window.find("title"));
    ASSERT_NE(title, nullptr);
    EXPECT_EQ(title->text(), "Settings");
    EXPECT_FLOAT_EQ(title->size(), 1.4f);

    auto* const ok = dynamic_cast<bul::Button*>(window.find("ok"));
    ASSERT_NE(ok, nullptr);
    EXPECT_EQ(ok->text(), "OK");
    auto* const cancel = dynamic_cast<bul::Button*>(window.find("cancel"));
    ASSERT_NE(cancel, nullptr);
    EXPECT_EQ(cancel->type(), bul::Button::Type::Secondary);

    auto* const remember = dynamic_cast<bul::Checkbox*>(window.find("remember"));
    ASSERT_NE(remember, nullptr);
    EXPECT_TRUE(remember->checked());

    auto const* const root = dynamic_cast<bul::Stack const*>(window.root.get());
    ASSERT_NE(root, nullptr);
    EXPECT_EQ(root->children().size(), 3u);
}

TEST(ScriptUi, RejectsAMalformedDocument) {
    auto const window = fixture::build("{ not json }");
    EXPECT_FALSE(window.ok());
    EXPECT_FALSE(window.error.empty());
}

TEST(ScriptUi, RejectsAnUnknownNodeType) {
    auto const window = fixture::build(R"({"root": {"type": "carousel"}})");
    EXPECT_FALSE(window.ok());
    EXPECT_NE(window.error.find("carousel"), std::string::npos);
}

TEST(ScriptUi, RequiresARoot) {
    auto const window = fixture::build("{}");
    EXPECT_FALSE(window.ok());
}

TEST(ScriptUi, ImplicitColumnForChildrenOnlyDocuments) {
    auto const window =
        fixture::build(R"({"children": [{"type": "label", "text": "a"}, {"type": "label", "text": "b"}]})");
    ASSERT_TRUE(window.ok()) << window.error;
    auto const* const root = dynamic_cast<bul::Stack const*>(window.root.get());
    ASSERT_NE(root, nullptr);
    EXPECT_EQ(root->children().size(), 2u);
}

TEST(ScriptUi, ButtonClickReachesTheSink) {
    std::vector<Event> events;
    auto const         window = buildWithEvents(R"({"root": {"type": "button", "id": "ok", "text": "OK"}})", events);
    ASSERT_TRUE(window.ok()) << window.error;
    auto* const button = dynamic_cast<bul::Button*>(window.find("ok"));
    ASSERT_NE(button, nullptr);

    button->notifyClick({0.f, 0.f});
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].id, "ok");
    EXPECT_EQ(events[0].type, "click");
    EXPECT_FALSE(events[0].hasFlag);
}

TEST(ScriptUi, InteractiveNodesWithoutAnIdStillReport) {
    std::vector<Event> events;
    auto const         window = buildWithEvents(R"({"root": {"type": "button", "text": "OK"}})", events);
    ASSERT_TRUE(window.ok()) << window.error;
    auto* const button = dynamic_cast<bul::Button*>(window.find("auto-1"));
    ASSERT_NE(button, nullptr);

    button->notifyClick({0.f, 0.f});
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].id, "auto-1");
}

TEST(ScriptUi, CheckboxChangeCarriesTheFlag) {
    std::vector<Event> events;
    auto const         window =
        buildWithEvents(R"({"root": {"type": "checkbox", "id": "remember", "text": "Remember"}})", events);
    ASSERT_TRUE(window.ok()) << window.error;
    auto* const box = dynamic_cast<bul::Checkbox*>(window.find("remember"));
    ASSERT_NE(box, nullptr);

    box->notifyClick({0.f, 0.f});
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].type, "change");
    EXPECT_TRUE(events[0].hasFlag);
    EXPECT_TRUE(events[0].flag);
}

TEST(ScriptUi, InputChangeCarriesTheText) {
    std::vector<Event> events;
    auto const window = buildWithEvents(R"({"root": {"type": "input", "id": "name", "placeholder": "name"}})", events);
    ASSERT_TRUE(window.ok()) << window.error;
    auto* const input = dynamic_cast<bul::Input*>(window.find("name"));
    ASSERT_NE(input, nullptr);

    input->textInput("Steve");
    ASSERT_FALSE(events.empty());
    EXPECT_EQ(events.back().type, "change");
    EXPECT_EQ(events.back().text, "Steve");
}

TEST(ScriptUi, SelectAndRadioReportTheirValue) {
    std::vector<Event> events;
    auto const         window = buildWithEvents(
        R"({
            "root": {"type": "column", "children": [
                {"type": "select", "id": "kind", "items": [{"value": "a"}, {"value": "b", "label": "B"}]},
                {"type": "radio", "id": "mode", "options": [{"value": "x"}, {"value": "y"}]}
            ]}
        })",
        events
    );
    ASSERT_TRUE(window.ok()) << window.error;
    auto* const select = dynamic_cast<bul::Select*>(window.find("kind"));
    ASSERT_NE(select, nullptr);
    EXPECT_EQ(select->displayText(), ""); // nothing selected yet

    bul::script::setValue(*select, "b");
    EXPECT_EQ(select->value(), "b");
    EXPECT_EQ(select->displayText(), "B");

    auto* const radio = dynamic_cast<bul::RadioGroup*>(window.find("mode"));
    ASSERT_NE(radio, nullptr);
    bul::script::setValue(*radio, "y");
    EXPECT_EQ(radio->value(), "y");
}

TEST(ScriptUi, FindByIdWalksTheLiveTree) {
    auto const window = fixture::build(R"({
        "root": {"type": "column", "id": "root", "children": [
            {"type": "row", "children": [
                {"type": "label", "id": "deep", "text": "x"}
            ]}
        ]}
    })");
    ASSERT_TRUE(window.ok()) << window.error;

    EXPECT_EQ(bul::script::findById(*window.root, "root"), window.root.get());
    EXPECT_EQ(bul::script::findById(*window.root, "deep"), window.find("deep"));
    EXPECT_EQ(bul::script::findById(*window.root, "missing"), nullptr);

    bul::Widget const& constant = *window.root;
    EXPECT_EQ(bul::script::findById(constant, "deep"), window.find("deep"));
}

TEST(ScriptUi, CommandsUpdateTheWidgetsTheyKnow) {
    auto const window = fixture::build(R"({
        "root": {"type": "column", "children": [
            {"type": "label", "id": "title", "text": "before"},
            {"type": "input", "id": "name", "value": "a"},
            {"type": "switch", "id": "on", "checked": false},
            {"type": "button", "id": "ok", "text": "OK"},
            {"type": "badge", "id": "tag", "text": "new"}
        ]}
    })");
    ASSERT_TRUE(window.ok()) << window.error;

    auto& title = *window.find("title");
    EXPECT_TRUE(bul::script::setText(title, "after"));
    EXPECT_EQ(dynamic_cast<bul::Label&>(title).text(), "after");

    auto& name = *window.find("name");
    EXPECT_TRUE(bul::script::setValue(name, "Steve"));
    auto& toggle = *window.find("on");
    EXPECT_TRUE(bul::script::setChecked(toggle, true));
    EXPECT_TRUE(dynamic_cast<bul::Switch&>(toggle).checked());

    auto& ok = *window.find("ok");
    EXPECT_TRUE(bul::script::setEnabled(ok, false));
    EXPECT_TRUE(dynamic_cast<bul::Button&>(ok).disabled());

    auto& tag = *window.find("tag");
    EXPECT_TRUE(bul::script::setText(tag, "old"));
    EXPECT_EQ(dynamic_cast<bul::Badge&>(tag).text(), "old");

    // A kind mismatch answers false instead of doing something surprising.
    EXPECT_FALSE(bul::script::setChecked(title, true));
    EXPECT_FALSE(bul::script::setValue(tag, "x"));
}

TEST(ScriptUi, ReadsBackValues) {
    auto const window = fixture::build(R"({
        "root": {"type": "column", "children": [
            {"type": "input", "id": "name", "value": "Steve"},
            {"type": "checkbox", "id": "remember", "checked": true},
            {"type": "label", "id": "title", "text": "Hi"}
        ]}
    })");
    ASSERT_TRUE(window.ok()) << window.error;

    std::string text;
    bool        flag{};
    bool        isFlag{};

    ASSERT_TRUE(bul::script::readValue(*window.find("name"), text, flag, isFlag));
    EXPECT_EQ(text, "Steve");
    EXPECT_FALSE(isFlag);

    text.clear();
    ASSERT_TRUE(bul::script::readValue(*window.find("remember"), text, flag, isFlag));
    EXPECT_TRUE(isFlag);
    EXPECT_TRUE(flag);

    text.clear();
    ASSERT_TRUE(bul::script::readValue(*window.find("title"), text, flag, isFlag));
    EXPECT_EQ(text, "Hi");
}

TEST(ScriptUi, LengthsResolveAgainstTheDocumentFont) {
    auto const window = fixture::build(R"({"root": {"type": "label", "text": "x", "margin": "1em"}})");
    ASSERT_TRUE(window.ok()) << window.error;
    EXPECT_FLOAT_EQ(window.root->margin().left, 9.f); // the neutral theme's font size

    auto themed =
        fixture::build(R"({"theme": {"fontSize": 20}, "root": {"type": "label", "text": "x", "margin": "1em"}})");
    ASSERT_TRUE(themed.ok()) << themed.error;
    EXPECT_FLOAT_EQ(themed.root->margin().left, 20.f);
}

TEST(ScriptUi, StyleObjectIsRead) {
    auto const window = fixture::build(R"({"root": {
        "type": "label", "text": "x",
        "style": {"color": "#112233", "backgroundColor": [255, 0, 0], "fontWeight": "bold", "opacity": 0.5}
    }})");
    ASSERT_TRUE(window.ok()) << window.error;
    bul::Style const& style = window.root->style();
    ASSERT_TRUE(style.color.has_value());
    EXPECT_EQ(*style.color, bul::Rgba::fromRgb(0x112233));
    ASSERT_TRUE(style.backgroundColor.has_value());
    EXPECT_EQ(*style.backgroundColor, bul::Rgba::fromRgb(0xFF0000));
    ASSERT_TRUE(style.fontWeight.has_value());
    EXPECT_EQ(*style.fontWeight, bul::FontWeight::Bold);
    ASSERT_TRUE(style.opacity.has_value());
    EXPECT_FLOAT_EQ(*style.opacity, 0.5f);
}

TEST(ScriptUi, BuildsATableFromCells) {
    auto const window = fixture::build(R"({"root": {
        "type": "table",
        "columns": [40, {"weight": 1}],
        "rows": [12, 12],
        "border": false,
        "cells": [
            {"row": 0, "column": 0, "control": {"type": "label", "text": "name"}},
            {"row": 0, "column": 1, "control": {"type": "label", "text": "Steve"}},
            {"row": 1, "column": 0, "control": {"type": "label", "text": "ping"}}
        ]
    }})");
    ASSERT_TRUE(window.ok()) << window.error;
    auto const* const table = dynamic_cast<bul::Table const*>(window.root.get());
    ASSERT_NE(table, nullptr);
    EXPECT_EQ(table->children().size(), 3u);
    EXPECT_FALSE(table->border());
}

TEST(ScriptUi, TableCellOutOfRangeIsAnError) {
    auto const window = fixture::build(R"({"root": {
        "type": "table",
        "cells": [{"row": 5000, "column": 0, "control": {"type": "label", "text": "x"}}]
    }})");
    EXPECT_FALSE(window.ok());
    EXPECT_NE(window.error.find("out of range"), std::string::npos);
}

TEST(ScriptUi, ThemeOverridesOnlyWhatItNames) {
    bul::Theme const base  = bul::Theme::neutral();
    auto const       theme = fixture::parseTheme(R"({"text": "#112233", "gap": 12})", base);
    ASSERT_TRUE(theme.has_value());
    EXPECT_EQ(theme->text, bul::Rgba::fromRgb(0x112233));
    EXPECT_FLOAT_EQ(theme->gap, 12.f);
    EXPECT_EQ(theme->primary, base.primary);
    EXPECT_FLOAT_EQ(theme->fontSize, base.fontSize);
}

TEST(ScriptUi, DocumentThemeIsReportedAndNotImplicit) {
    auto const withoutTheme = fixture::build(R"({"root": {"type": "label", "text": "x"}})");
    ASSERT_TRUE(withoutTheme.ok()) << withoutTheme.error;
    EXPECT_FALSE(withoutTheme.theme.has_value());

    auto const withTheme = fixture::build(R"({"theme": {"gap": 3}, "root": {"type": "label", "text": "x"}})");
    ASSERT_TRUE(withTheme.ok()) << withTheme.error;
    ASSERT_TRUE(withTheme.theme.has_value());
    EXPECT_FLOAT_EQ(withTheme.theme->gap, 3.f);
}

TEST(ScriptUi, MalformedThemeIsAnError) {
    std::string error;
    EXPECT_FALSE(fixture::parseTheme("[]", bul::Theme::neutral(), &error).has_value());
    EXPECT_FALSE(error.empty());
}

TEST(ScriptUi, ThemeDocumentReadsTheWholeStyleLayer) {
    auto const parsed = fixture::parseTheme(
        R"({
            "text": "#336699",
            "gap": 12,
            "scrim": 0.4,
            "color": "#ABCDEF",
            "bold": true,
            "textAlign": "center",
            "borderWidth": 2
        })",
        bul::Theme::neutral()
    );
    ASSERT_TRUE(parsed.has_value());
    EXPECT_FLOAT_EQ(parsed->gap, 12.f);
    EXPECT_FLOAT_EQ(parsed->scrim, 0.4f);
    EXPECT_EQ(parsed->text, bul::Rgba::fromRgb(0x336699));
    // The style layer too.
    ASSERT_TRUE(parsed->color.has_value());
    EXPECT_EQ(*parsed->color, bul::Rgba::fromRgb(0xABCDEF));
    EXPECT_TRUE(parsed->bold);
    ASSERT_TRUE(parsed->textAlign.has_value());
    EXPECT_EQ(*parsed->textAlign, bul::Align::Center);
    ASSERT_TRUE(parsed->borderWidth.has_value());
    EXPECT_FLOAT_EQ(*parsed->borderWidth, 2.f);
}
