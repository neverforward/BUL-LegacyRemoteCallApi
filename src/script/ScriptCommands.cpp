#include "script/ScriptInternal.h"

#include <string>
#include <string_view>
#include <utility>

namespace bul::script {

Widget* Window::find(std::string_view id) const noexcept {
    for (auto const& entry : index) {
        if (entry.first == id) {
            return entry.second;
        }
    }
    return nullptr;
}

namespace {

template <class WidgetT>
[[nodiscard]] WidgetT* findWidget(WidgetT& widget, std::string_view id) {
    if (widget.id() == id) {
        return &widget;
    }
    for (Widget* const child : widget.children()) {
        if (child == nullptr) {
            continue;
        }
        if (auto* const found = findWidget(*child, id)) {
            return found;
        }
    }
    return nullptr;
}

} // namespace

Widget* findById(Widget& widget, std::string_view id) { return findWidget(widget, id); }

Widget const* findById(Widget const& widget, std::string_view id) { return findWidget(widget, id); }

bool setText(Widget& widget, std::string text) {
    if (auto* const label = dynamic_cast<Label*>(&widget)) {
        label->text(std::move(text));
        return true;
    }
    if (auto* const button = dynamic_cast<Button*>(&widget)) {
        button->text(std::move(text));
        return true;
    }
    if (auto* const badge = dynamic_cast<Badge*>(&widget)) {
        badge->text(std::move(text));
        return true;
    }
    if (auto* const input = dynamic_cast<Input*>(&widget)) {
        input->value(std::move(text));
        return true;
    }
    return false;
}

bool setValue(Widget& widget, std::string const& text) {
    if (auto* const input = dynamic_cast<Input*>(&widget)) {
        input->value(text);
        return true;
    }
    if (auto* const select = dynamic_cast<Select*>(&widget)) {
        select->value(text);
        return true;
    }
    if (auto* const radio = dynamic_cast<RadioGroup*>(&widget)) {
        radio->value(text);
        return true;
    }
    return false;
}

bool setChecked(Widget& widget, bool checked) {
    if (auto* const checkbox = dynamic_cast<Checkbox*>(&widget)) {
        checkbox->checked(checked);
        return true;
    }
    if (auto* const toggle = dynamic_cast<Switch*>(&widget)) {
        toggle->checked(checked);
        return true;
    }
    return false;
}

bool setEnabled(Widget& widget, bool enabled) {
    bool const disabled = !enabled;
    if (auto* const button = dynamic_cast<Button*>(&widget)) {
        button->disabled(disabled);
        return true;
    }
    if (auto* const input = dynamic_cast<Input*>(&widget)) {
        input->disabled(disabled);
        return true;
    }
    if (auto* const checkbox = dynamic_cast<Checkbox*>(&widget)) {
        checkbox->disabled(disabled);
        return true;
    }
    if (auto* const toggle = dynamic_cast<Switch*>(&widget)) {
        toggle->disabled(disabled);
        return true;
    }
    if (auto* const select = dynamic_cast<Select*>(&widget)) {
        select->disabled(disabled);
        return true;
    }
    if (auto* const radio = dynamic_cast<RadioGroup*>(&widget)) {
        radio->disabled(disabled);
        return true;
    }
    if (auto* const field = dynamic_cast<Field*>(&widget)) {
        field->disabled(disabled);
        return true;
    }
    return false;
}

bool readValue(Widget const& widget, std::string& text, bool& flag, bool& isFlag) {
    isFlag = false;
    if (auto const* const input = dynamic_cast<Input const*>(&widget)) {
        text = input->value();
        return true;
    }
    if (auto const* const select = dynamic_cast<Select const*>(&widget)) {
        text = select->value();
        return true;
    }
    if (auto const* const radio = dynamic_cast<RadioGroup const*>(&widget)) {
        text = radio->value();
        return true;
    }
    if (auto const* const checkbox = dynamic_cast<Checkbox const*>(&widget)) {
        flag   = checkbox->checked();
        isFlag = true;
        return true;
    }
    if (auto const* const toggle = dynamic_cast<Switch const*>(&widget)) {
        flag   = toggle->checked();
        isFlag = true;
        return true;
    }
    if (auto const* const label = dynamic_cast<Label const*>(&widget)) {
        text = label->text();
        return true;
    }
    if (auto const* const button = dynamic_cast<Button const*>(&widget)) {
        text = button->text();
        return true;
    }
    if (auto const* const badge = dynamic_cast<Badge const*>(&widget)) {
        text = badge->text();
        return true;
    }
    return false;
}

} // namespace bul::script
