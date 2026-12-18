#include "script/ScriptInternal.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "bul/Layout.h"
#include "bul/Literals.h"
#include "bul/Spec.h"

namespace bul::script {

[[nodiscard]] std::function<void(std::string, std::string, bool, bool)> emitter(EventSink sink, std::string id) {
    if (!sink) {
        return {};
    }
    return [sink = std::move(sink), id = std::move(id)](std::string type, std::string text, bool flag, bool hasFlag) {
        sink(Event{id, std::move(type), std::move(text), flag, hasFlag});
    };
}

[[nodiscard]] float unitsOf(Document const& node, std::string_view key, float fallback, State const& state) {
    if (auto const* found = node.member(key)) {
        if (auto const value = parseUnits(*found, state.baseFont)) {
            return *value;
        }
    }
    return fallback;
}

[[nodiscard]] std::size_t countOf(Document const& node, std::string_view key, std::size_t fallback) {
    auto const* found = node.member(key);
    if (found == nullptr || !found->isNumber()) {
        return fallback;
    }
    double const value = found->asNumber();
    return value <= 0.0 ? 0 : static_cast<std::size_t>(value);
}

[[nodiscard]] std::shared_ptr<spec::Node> buildNode(Document const& node, State& state);

[[nodiscard]] std::vector<std::shared_ptr<spec::Node>> buildChildren(Document const& node, State& state) {
    std::vector<std::shared_ptr<spec::Node>> children;
    auto const*                              found = node.member("children");
    if (found == nullptr || !found->isArray()) {
        return children;
    }
    for (auto const& item : found->items()) {
        if (auto const child = buildNode(item, state)) {
            children.push_back(child);
        }
    }
    return children;
}

/// The base properties every node can carry, as the `Common` it is built with.
void readCommon(Document const& node, spec::Common& common, State const& state) {
    common.margin      = unitsOf(node, "margin", 0.f, state);
    common.fixedWidth  = unitsOf(node, "width", 0.f, state);
    common.fixedHeight = unitsOf(node, "height", 0.f, state);
    common.minWidth    = unitsOf(node, "minWidth", 0.f, state);
    common.minHeight   = unitsOf(node, "minHeight", 0.f, state);
    common.maxWidth    = unitsOf(node, "maxWidth", 0.f, state);
    common.maxHeight   = unitsOf(node, "maxHeight", 0.f, state);
    common.className   = node.stringOf("className");
    common.id          = node.stringOf("id");
    if (auto const* found = node.member("style")) {
        common.style = parseStyle(*found);
    }
}

/// The id a node is addressed by, registered on the node itself. An interactive
/// node without one still gets generated a name, so its events carry something
/// `ids()` lists.
[[nodiscard]] std::string ensureId(spec::Common& common, bool interactive, State& state) {
    if (common.id.empty() && interactive) {
        common.id = state.nextId();
    }
    return common.id;
}

/// Attaches the `click` handler a node asks for with `"clickable": true`.
void wireClick(spec::Common& common, Document const& node, State& state) {
    if (!node.boolOf("clickable", false)) {
        return;
    }
    std::string const id = ensureId(common, true, state);
    if (auto handler = emitter(state.sink, id)) {
        common.onClick = [handler] { handler("click", {}, false, false); };
    }
}

[[nodiscard]] std::shared_ptr<spec::Node> buildLabel(Document const& node, State& state) {
    spec::Label label;
    readCommon(node, label.common, state);
    label.text      = node.stringOf("text");
    label.font.size = static_cast<float>(node.numberOf("size", 1.0));
    if (auto const* found = node.member("color")) {
        if (auto const color = parseColor(*found)) {
            label.font.color = *color;
        }
    }
    if (auto const* found = node.member("align")) {
        label.align = parseAlign(*found, Align::Left);
    }
    if (auto const* found = node.member("verticalAlign")) {
        label.verticalAlign = parseVAlign(*found, VAlign::Top);
    }
    label.wrap        = node.boolOf("wrap", false);
    label.wrapWidth   = unitsOf(node, "maxWidth", 0.f, state);
    label.maxLines    = countOf(node, "maxLines", 0);
    label.lineSpacing = static_cast<float>(node.numberOf("lineSpacing", 0.0));
    label.elide       = node.boolOf("elide", true);
    label.muted       = node.boolOf("muted", false);
    wireClick(label.common, node, state);
    return spec::node(std::move(label));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildButton(Document const& node, State& state) {
    spec::Button button;
    readCommon(node, button.common, state);
    button.text = node.stringOf("text");
    if (auto const* found = node.member("variant")) {
        button.type = parseButtonType(*found, Button::Type::Default);
    } else if (auto const* found = node.member("buttonType")) {
        button.type = parseButtonType(*found, Button::Type::Default);
    }
    if (auto const* found = node.member("size")) {
        button.size = parseButtonSize(*found, Button::Size::Default);
    }
    button.disabled = node.boolOf("disabled", false);

    // A button carries its action on the node, not on `Common`: both would run.
    std::string const id = ensureId(button.common, true, state);
    if (auto handler = emitter(state.sink, id)) {
        button.onClick = [handler] { handler("click", {}, false, false); };
    }
    return spec::node(std::move(button));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildBadge(Document const& node, State& state) {
    spec::Badge badge;
    readCommon(node, badge.common, state);
    badge.text = node.stringOf("text");
    if (auto const* found = node.member("variant")) {
        badge.variant = parseBadgeVariant(*found, Badge::Variant::Default);
    }
    wireClick(badge.common, node, state);
    return spec::node(std::move(badge));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildInput(Document const& node, State& state) {
    spec::Input input;
    readCommon(node, input.common, state);
    input.value       = node.stringOf("value");
    input.placeholder = node.stringOf("placeholder");
    if (auto const* found = node.member("kind")) {
        input.kind = parseInputKind(*found, Input::Kind::Text);
    }
    input.disabled      = node.boolOf("disabled", false);
    input.invalid       = node.boolOf("invalid", false);
    input.required      = node.boolOf("required", false);
    input.maxLength     = countOf(node, "maxLength", 0);
    input.filePath      = node.stringOf("filePath");
    input.chooseText    = node.stringOf("chooseText", "Choose File");
    input.emptyFileText = node.stringOf("emptyFileText", "No file chosen");

    std::string const id = ensureId(input.common, true, state);
    if (auto handler = emitter(state.sink, id)) {
        input.onChange = [handler](std::string const& text) { handler("change", text, false, false); };
        input.onSubmit = [handler](std::string const& text) { handler("submit", text, false, false); };
        input.onChoose = [handler](std::string const& path) { handler("change", path, false, false); };
    }
    return spec::node(std::move(input));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildCheckbox(Document const& node, State& state) {
    spec::Checkbox checkbox;
    readCommon(node, checkbox.common, state);
    checkbox.text          = node.stringOf("text");
    checkbox.checked       = node.boolOf("checked", false);
    checkbox.indeterminate = node.boolOf("indeterminate", false);
    checkbox.readOnly      = node.boolOf("readOnly", false);
    checkbox.disabled      = node.boolOf("disabled", false);
    checkbox.invalid       = node.boolOf("invalid", false);
    checkbox.required      = node.boolOf("required", false);

    std::string const id = ensureId(checkbox.common, true, state);
    if (auto handler = emitter(state.sink, id)) {
        checkbox.onCheckedChange = [handler](bool value) { handler("change", {}, value, true); };
    }
    return spec::node(std::move(checkbox));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildSwitch(Document const& node, State& state) {
    spec::Switch toggle;
    readCommon(node, toggle.common, state);
    toggle.text     = node.stringOf("text");
    toggle.checked  = node.boolOf("checked", false);
    toggle.readOnly = node.boolOf("readOnly", false);
    toggle.disabled = node.boolOf("disabled", false);
    toggle.invalid  = node.boolOf("invalid", false);
    toggle.required = node.boolOf("required", false);

    std::string const id = ensureId(toggle.common, true, state);
    if (auto handler = emitter(state.sink, id)) {
        toggle.onCheckedChange = [handler](bool value) { handler("change", {}, value, true); };
    }
    return spec::node(std::move(toggle));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildSelect(Document const& node, State& state) {
    spec::Select select;
    readCommon(node, select.common, state);
    select.placeholder = node.stringOf("placeholder");
    select.value       = node.stringOf("value");
    select.disabled    = node.boolOf("disabled", false);
    select.required    = node.boolOf("required", false);
    select.open        = node.boolOf("open", false);
    if (auto const* items = node.member("items"); items != nullptr && items->isArray()) {
        for (auto const& item : items->items()) {
            spec::Select::Item option;
            option.value    = item.stringOf("value");
            option.label    = item.stringOf("label", option.value);
            option.disabled = item.boolOf("disabled", false);
            select.items.push_back(std::move(option));
        }
    }
    std::string const id = ensureId(select.common, true, state);
    if (auto handler = emitter(state.sink, id)) {
        select.onValueChange = [handler](std::string const& value) { handler("change", value, false, false); };
    }
    return spec::node(std::move(select));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildRadio(Document const& node, State& state) {
    spec::RadioGroup radio;
    readCommon(node, radio.common, state);
    radio.value = node.stringOf("value");
    if (auto const* found = node.member("direction")) {
        radio.direction = parseDirection(*found, Stack::Direction::Vertical);
    }
    if (auto const* found = node.member("gap"); found != nullptr) {
        if (auto const value = parseUnits(*found, state.baseFont)) {
            radio.gap = *value;
        }
    }
    radio.disabled = node.boolOf("disabled", false);
    radio.readOnly = node.boolOf("readOnly", false);
    radio.invalid  = node.boolOf("invalid", false);
    radio.required = node.boolOf("required", false);
    if (auto const* options = node.member("options"); options != nullptr && options->isArray()) {
        for (auto const& item : options->items()) {
            spec::RadioGroup::Option option;
            option.value    = item.stringOf("value");
            option.text     = item.stringOf("text", option.value);
            option.disabled = item.boolOf("disabled", false);
            radio.options.push_back(std::move(option));
        }
    }
    std::string const id = ensureId(radio.common, true, state);
    if (auto handler = emitter(state.sink, id)) {
        radio.onValueChange = [handler](std::string const& value) { handler("change", value, false, false); };
    }
    return spec::node(std::move(radio));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildGrid(Document const& node, State& state) {
    spec::Grid grid;
    readCommon(node, grid.common, state);
    grid.columns = countOf(node, "columns", 2);
    if (auto const* found = node.member("gap"); found != nullptr) {
        if (auto const value = parseUnits(*found, state.baseFont)) {
            grid.gap = *value;
        }
    }
    grid.children = buildChildren(node, state);
    return spec::node(std::move(grid));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildScroll(Document const& node, State& state) {
    spec::ScrollView scroll;
    readCommon(node, scroll.common, state);
    scroll.viewport  = unitsOf(node, "viewport", 0.f, state);
    scroll.wheelStep = unitsOf(node, "wheelStep", 24.f, state);
    scroll.scrollbar = node.boolOf("scrollbar", true);
    if (auto const* content = node.member("content"); content != nullptr && content->isObject()) {
        scroll.content = buildNode(*content, state);
    } else {
        auto const  children = buildChildren(node, state);
        spec::Stack column;
        column.direction = Stack::Direction::Vertical;
        column.children.reserve(children.size());
        for (auto const& child : children) {
            column.children.emplace_back(child);
        }
        scroll.content = spec::node(std::move(column));
    }
    return spec::node(std::move(scroll));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildField(Document const& node, State& state) {
    spec::Field field;
    readCommon(node, field.common, state);
    field.label       = node.stringOf("label");
    field.description = node.stringOf("description");
    if (auto const* found = node.member("orientation")) {
        field.orientation = parseOrientation(*found, Field::Orientation::Vertical);
    }
    if (auto const* found = node.member("gap"); found != nullptr) {
        if (auto const value = parseUnits(*found, state.baseFont)) {
            field.gap = *value;
        }
    }
    field.disabled = node.boolOf("disabled", false);
    field.invalid  = node.boolOf("invalid", false);
    field.required = node.boolOf("required", false);
    if (auto const* control = node.member("control"); control != nullptr && control->isObject()) {
        field.control = buildNode(*control, state);
    }
    return spec::node(std::move(field));
}

[[nodiscard]] std::vector<layout::Track> parseTracks(Document const& node, std::string_view key) {
    std::vector<layout::Track> tracks;
    auto const*                found = node.member(key);
    if (found == nullptr || !found->isArray()) {
        return tracks;
    }
    for (auto const& item : found->items()) {
        layout::Track track;
        if (item.isNumber()) {
            track.value = static_cast<float>(item.asNumber());
        } else if (item.isObject()) {
            track.value  = static_cast<float>(item.numberOf("value", 0.0));
            track.weight = static_cast<float>(item.numberOf("weight", 0.0));
        }
        tracks.push_back(track);
    }
    return tracks;
}

[[nodiscard]] std::shared_ptr<spec::Node> buildTable(Document const& node, State& state) {
    spec::Table table;
    readCommon(node, table.common, state);
    table.columns     = parseTracks(node, "columns");
    table.rows        = parseTracks(node, "rows");
    table.columnGap   = unitsOf(node, "columnGap", unitsOf(node, "gap", 0.f, state), state);
    table.rowGap      = unitsOf(node, "rowGap", unitsOf(node, "gap", 0.f, state), state);
    table.padding     = unitsOf(node, "padding", 0.f, state);
    table.cellPadding = unitsOf(node, "cellPadding", 4.f, state);
    table.border      = node.boolOf("border", true);
    if (auto const* found = node.member("borderColor")) {
        if (auto const color = parseColor(*found)) {
            table.borderColor = *color;
        }
    }
    if (auto const* cells = node.member("cells"); cells != nullptr && cells->isArray()) {
        for (auto const& item : cells->items()) {
            auto const* control = item.member("control");
            if (control == nullptr || !control->isObject()) {
                continue;
            }
            std::size_t const row    = countOf(item, "row", 0);
            std::size_t const column = countOf(item, "column", 0);
            // A cell grows the table to row x column cells, so an out-of-range
            // index is a document error, not a request to allocate a huge grid.
            if (row >= kMaxTableTracks || column >= kMaxTableTracks) {
                state.fail("a table cell row or column is out of range");
                return nullptr;
            }
            spec::Table::Cell cell;
            cell.row     = row;
            cell.column  = column;
            cell.control = buildNode(*control, state);
            table.cells.push_back(std::move(cell));
        }
    }
    return spec::node(std::move(table));
}

[[nodiscard]] std::shared_ptr<spec::Node> buildStack(Document const& node, Stack::Direction direction, State& state) {
    spec::Stack stack;
    readCommon(node, stack.common, state);
    stack.direction = direction;
    if (auto const* found = node.member("gap"); found != nullptr) {
        if (auto const value = parseUnits(*found, state.baseFont)) {
            stack.gap = *value;
        }
    }
    if (auto const* children = node.member("children"); children != nullptr && children->isArray()) {
        for (auto const& item : children->items()) {
            auto const child = buildNode(item, state);
            if (!child) {
                continue;
            }
            auto const stretch = static_cast<float>(item.numberOf("stretch", 0.0));
            stack.children.emplace_back(child, stretch);
        }
    }
    wireClick(stack.common, node, state);
    return spec::node(std::move(stack));
}

struct DepthGuard {
    State& state;
    explicit DepthGuard(State& owner) : state(owner) { ++state.depth; }
    DepthGuard(DepthGuard const&)            = delete;
    DepthGuard& operator=(DepthGuard const&) = delete;
    ~DepthGuard() { --state.depth; }
    [[nodiscard]] bool overLimit() const noexcept { return state.depth > kMaxDepth; }
};

[[nodiscard]] std::shared_ptr<spec::Node> buildRow(Document const& node, State& state) {
    return buildStack(node, Stack::Direction::Horizontal, state);
}

[[nodiscard]] std::shared_ptr<spec::Node> buildColumn(Document const& node, State& state) {
    return buildStack(node, Stack::Direction::Vertical, state);
}

using NodeBuilder = std::shared_ptr<spec::Node> (*)(Document const&, State&);

struct NodeType {
    std::string_view type;
    NodeBuilder      build;
};

/// Every accepted `type`, with its spelling aliases. One lookup replaces the chain
/// of comparisons the dispatcher used to have.
constexpr NodeType kNodeTypes[] = {
    {"label",      buildLabel   },
    {"text",       buildLabel   },
    {"button",     buildButton  },
    {"badge",      buildBadge   },
    {"input",      buildInput   },
    {"textfield",  buildInput   },
    {"checkbox",   buildCheckbox},
    {"switch",     buildSwitch  },
    {"toggle",     buildSwitch  },
    {"select",     buildSelect  },
    {"dropdown",   buildSelect  },
    {"radio",      buildRadio   },
    {"radiogroup", buildRadio   },
    {"row",        buildRow     },
    {"hstack",     buildRow     },
    {"column",     buildColumn  },
    {"vstack",     buildColumn  },
    {"stack",      buildColumn  },
    {"grid",       buildGrid    },
    {"scroll",     buildScroll  },
    {"scrollview", buildScroll  },
    {"field",      buildField   },
    {"table",      buildTable   },
};

[[nodiscard]] std::shared_ptr<spec::Node> buildNode(Document const& node, State& state) {
    DepthGuard guard{state};
    if (guard.overLimit()) {
        state.fail("the document nests deeper than " + std::to_string(kMaxDepth) + " levels");
        return nullptr;
    }
    if (!node.isObject()) {
        state.fail("every node must be an object");
        return nullptr;
    }
    std::string const type = node.stringOf("type");
    if (type.empty()) {
        state.fail("every node needs a \"type\"");
        return nullptr;
    }
    for (auto const& entry : kNodeTypes) {
        if (entry.type == type) {
            return entry.build(node, state);
        }
    }
    state.fail("unknown node type \"" + type + "\"");
    return nullptr;
}

void collectIds(Widget& widget, std::vector<std::pair<std::string, Widget*>>& out) {
    if (!widget.id().empty()) {
        out.emplace_back(widget.id(), &widget);
    }
    for (Widget* const child : widget.children()) {
        if (child != nullptr) {
            collectIds(*child, out);
        }
    }
}
Window buildDocument(Document const& document, EventSink sink) {
    Window window;
    if (!document.isObject()) {
        window.error = "the document must be an object";
        return window;
    }

    State state;
    state.sink     = std::move(sink);
    state.baseFont = Theme::neutral().fontSize;

    if (auto const* themeDocument = document.member("theme")) {
        auto parsed = themeFromDocument(*themeDocument, Theme::neutral(), &window.error);
        if (!parsed) {
            return window;
        }
        window.theme   = *parsed;
        state.baseFont = parsed->fontSize > 0.f ? parsed->fontSize : state.baseFont;
    }

    Document const* root = document.member("root");
    if (root == nullptr) {
        root = &document; // a document that is itself the root node
    }
    std::shared_ptr<spec::Node> rootNode;
    if (root->member("type") == nullptr && root->member("children") != nullptr) {
        rootNode = buildStack(*root, Stack::Direction::Vertical, state);
    } else {
        rootNode = buildNode(*root, state);
    }
    if (!state.error.empty()) {
        window.error = state.error;
        return window;
    }
    if (!rootNode) {
        window.error = "the document produced no widget";
        return window;
    }
    window.root = spec::build(*rootNode);
    if (!window.root) {
        window.error = "the document produced no widget";
        return window;
    }
    collectIds(*window.root, window.index);
    return window;
}

} // namespace bul::script
