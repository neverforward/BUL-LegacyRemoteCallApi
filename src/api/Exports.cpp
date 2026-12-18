#include "api/Exports.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "bul/Modal.h"
#include "bul/Version.h"
#include "bul/Widget.h"
#include "script/ScriptUi.h"

#include "api/Binding.h"
#include "api/ValueBridge.h"
#include "mod/Mod.h"

namespace bulrapi {

namespace {

/// The script polls, so a plugin that stops polling must not grow the queue for
/// ever: the oldest events are dropped first.
constexpr std::size_t kMaxQueuedEvents = 512;

/// The script-visible state. `bul::editWindow` / `bul::queryWindow` lend the
/// library's tree lock, so nothing here holds a `Widget*` between calls: every
/// command looks its widget up again on the live tree.
struct ScriptState {
    std::mutex                      mutex{};
    std::vector<bul::script::Event> events{};
    bool                            open{};
    std::string                     error{};
};

ScriptState& state() {
    static ScriptState instance;
    return instance;
}

[[nodiscard]] RemoteCall::ValueType eventValue(bul::script::Event const& event) {
    RemoteCall::ValueType::ObjectType object;
    object.emplace("type", RemoteCall::ValueType(event.type));
    if (!event.id.empty()) {
        object.emplace("id", RemoteCall::ValueType(event.id));
    }
    if (event.hasFlag) {
        object.emplace("value", RemoteCall::ValueType(event.flag));
    } else if (!event.text.empty()) {
        object.emplace("value", RemoteCall::ValueType(event.text));
    }
    return RemoteCall::ValueType(std::move(object));
}

/// The sink handed to the builder. Widget handlers run on the input or paint
/// thread, so it only appends to the queue.
[[nodiscard]] bul::script::EventSink sink() {
    return [](bul::script::Event const& event) {
        ScriptState&    target = state();
        std::lock_guard lock{target.mutex};
        if (target.events.size() >= kMaxQueuedEvents) {
            target.events.erase(target.events.begin());
        }
        target.events.push_back(event);
    };
}

bool fail(std::string message) {
    ScriptState&    target = state();
    std::lock_guard lock{target.mutex};
    target.error = std::move(message);
    return false;
}

void succeed() {
    ScriptState&    target = state();
    std::lock_guard lock{target.mutex};
    target.error.clear();
}

/// Drops the open flag once the window is gone and reports the close to the
/// script. Called without holding our mutex: `modalVisible` takes the host's.
void syncClosed() {
    bool const      visible = bul::modalVisible();
    ScriptState&    target  = state();
    std::lock_guard lock{target.mutex};
    if (!target.open || visible) {
        return;
    }
    target.open = false;
    target.events.push_back(bul::script::Event{"", "close", {}, false, false});
}

std::string widgetError(std::string const& id) { return "no widget with id \"" + id + "\" is in the open window"; }

bool openDocument(RemoteCall::ValueType const& value) {
    syncClosed();
    if (bul::modalVisible()) {
        return fail("a window is already open");
    }
    bul::script::Window window = bul::script::build(fromRemote(value), sink());
    if (!window.ok()) {
        return fail(window.error);
    }
    // The theme goes in before the first frame paints with it.
    if (window.theme) {
        bul::setTheme(*window.theme);
    }
    if (!bul::showModal(std::move(window.root))) {
        return fail("the client is not ready to open a window");
    }
    ScriptState&    target = state();
    std::lock_guard lock{target.mutex};
    target.events.clear();
    target.open = true;
    target.error.clear();
    return true;
}

bool closeWindow() {
    syncClosed();
    if (!bul::modalVisible()) {
        return fail("no window is open");
    }
    bul::closeModal();
    return true;
}

/// Reads a widget value on the library's tree lock: the window cannot be swapped
/// out underneath the read.
bool read(std::string const& id, std::string& text, bool& flag, bool& isFlag) {
    bool       found   = false;
    bool       applied = false;
    bool const open    = bul::queryWindow([&](bul::Widget const& root) {
        if (bul::Widget const* const widget = bul::script::findById(root, id)) {
            found   = true;
            applied = bul::script::readValue(*widget, text, flag, isFlag);
        }
    });
    if (!open) {
        return fail("no window is open");
    }
    if (!found) {
        return fail(widgetError(id));
    }
    if (!applied) {
        return fail("the widget \"" + id + "\" has no value");
    }
    succeed();
    return true;
}

/// Applies a widget change on the library's tree lock, so a command from a script
/// and a frame being drawn never overlap.
template <class Mutate>
bool write(std::string const& id, Mutate&& mutate) {
    bool       found   = false;
    bool       applied = false;
    bool const open    = bul::editWindow([&](bul::Widget& root) {
        if (bul::Widget* const widget = bul::script::findById(root, id)) {
            found   = true;
            applied = mutate(*widget);
        }
    });
    if (!open) {
        return fail("no window is open");
    }
    if (!found) {
        return fail(widgetError(id));
    }
    if (!applied) {
        return fail("the widget \"" + id + "\" does not take that change");
    }
    succeed();
    return true;
}

bool setThemeDocument(RemoteCall::ValueType const& value) {
    std::string error;
    auto const  parsed = bul::script::parseTheme(fromRemote(value), bul::theme(), &error);
    if (!parsed) {
        return fail("theme: " + error);
    }
    bul::setTheme(*parsed);
    succeed();
    return true;
}

bool widgetExists(std::string const& id) {
    bool exists = false;
    bul::queryWindow([&](bul::Widget const& root) { exists = bul::script::findById(root, id) != nullptr; });
    return exists;
}

std::vector<std::string> widgetIds() {
    std::vector<std::string> ids;
    bul::queryWindow([&ids](bul::Widget const& root) {
        std::vector<bul::Widget const*> pending{&root};
        while (!pending.empty()) {
            bul::Widget const* const widget = pending.back();
            pending.pop_back();
            if (!widget->id().empty()) {
                ids.push_back(widget->id());
            }
            for (bul::Widget* const child : widget->children()) {
                if (child != nullptr) {
                    pending.push_back(child);
                }
            }
        }
    });
    // A script printing the list expects a stable order.
    std::sort(ids.begin(), ids.end());
    return ids;
}

std::string getValueOf(std::string const& id) {
    std::string text;
    bool        flag{};
    bool        isFlag{};
    if (!read(id, text, flag, isFlag)) {
        return {};
    }
    if (isFlag) {
        return flag ? "true" : "false";
    }
    return text;
}

bool getCheckedOf(std::string const& id) {
    std::string text;
    bool        flag{};
    bool        isFlag{};
    return read(id, text, flag, isFlag) && isFlag && flag;
}

// ------------------------------------------------------------------ publishing

std::mutex        gInstallMutex{};
bool              gInstalled{};
std::atomic<bool> gExported{false};

bool exportWindowApi() {
    bool ok = true;
    ok      = exportAs(kNamespace, "apiVersion", []() -> std::int64_t { return kApiVersion; }) && ok;
    ok      = exportAs(kNamespace, "version", []() -> std::string { return BUL_VERSION_STRING; }) && ok;
    ok      = exportAs(
                  kNamespace,
                  "open",
                  [](RemoteCall::ValueType const& document) -> bool { return openDocument(document); }
              )
           && ok;
    ok      = exportAs(kNamespace, "close", []() -> bool { return closeWindow(); }) && ok;
    ok      = exportAs(
                  kNamespace,
                  "isOpen",
                  []() -> bool {
                 syncClosed();
                 ScriptState&    target = state();
                 std::lock_guard lock{target.mutex};
                 return target.open;
                  }
              )
           && ok;
    ok      = exportAs(
                  kNamespace,
                  "pollEvent",
                  []() -> RemoteCall::ValueType {
                 syncClosed();
                 ScriptState&    target = state();
                 std::lock_guard lock{target.mutex};
                 if (target.events.empty()) {
                     return RemoteCall::ValueType{std::nullptr_t{}};
                 }
                 bul::script::Event event = std::move(target.events.front());
                 target.events.erase(target.events.begin());
                 return eventValue(event);
                  }
              )
           && ok;
    return exportAs(
               kNamespace,
               "pollEvents",
               []() -> RemoteCall::ValueType::ArrayType {
                   syncClosed();
                   ScriptState&                     target = state();
                   std::lock_guard                  lock{target.mutex};
                   std::vector<bul::script::Event>  events = std::move(target.events);
                   RemoteCall::ValueType::ArrayType values;
                   target.events.clear();
                   values.reserve(events.size());
                   for (auto const& event : events) {
                       values.push_back(eventValue(event));
                   }
                   return values;
               }
           )
        && ok;
}

bool exportWidgetApi() {
    bool ok = true;
    ok      = exportAs(
                  kNamespace,
                  "setText",
                  [](std::string const& id, std::string const& text) -> bool {
                 return write(id, [text](bul::Widget& widget) { return bul::script::setText(widget, text); });
                  }
              )
           && ok;
    ok = exportAs(kNamespace, "getText", [](std::string const& id) -> std::string { return getValueOf(id); }) && ok;
    ok = exportAs(
             kNamespace,
             "setValue",
             [](std::string const& id, std::string const& value) -> bool {
                 return write(id, [value](bul::Widget& widget) { return bul::script::setValue(widget, value); });
             }
         )
      && ok;
    ok = exportAs(kNamespace, "getValue", [](std::string const& id) -> std::string { return getValueOf(id); }) && ok;
    ok = exportAs(
             kNamespace,
             "setChecked",
             [](std::string const& id, bool checked) -> bool {
                 return write(id, [checked](bul::Widget& widget) { return bul::script::setChecked(widget, checked); });
             }
         )
      && ok;
    ok = exportAs(kNamespace, "getChecked", [](std::string const& id) -> bool { return getCheckedOf(id); }) && ok;
    ok = exportAs(
             kNamespace,
             "setEnabled",
             [](std::string const& id, bool enabled) -> bool {
                 return write(id, [enabled](bul::Widget& widget) { return bul::script::setEnabled(widget, enabled); });
             }
         )
      && ok;
    ok = exportAs(kNamespace, "exists", [](std::string const& id) -> bool { return widgetExists(id); }) && ok;
    return exportAs(kNamespace, "ids", []() -> std::vector<std::string> { return widgetIds(); }) && ok;
}

bool exportThemeApi() {
    bool ok = true;
    ok      = exportAs(
                  kNamespace,
                  "setTheme",
                  [](RemoteCall::ValueType const& document) -> bool { return setThemeDocument(document); }
              )
           && ok;
    return exportAs(
               kNamespace,
               "getTheme",
               []() -> RemoteCall::ValueType { return RemoteCall::ValueType(themeToValue(bul::theme())); }
           )
        && ok;
}

bool exportMetaApi() {
    bool ok = true;
    ok      = exportAs(kNamespace, "lastError", []() -> std::string { return lastError(); }) && ok;
    return ok;
}

void exportAll() {
    bool const ok = exportWindowApi() && exportWidgetApi() && exportThemeApi() && exportMetaApi();

    auto& logger = Mod::getInstance().getSelf().getLogger();
    if (ok) {
        gExported = true;
        logger.info("bulrapi: scripting API registered under '{}'", kNamespace);
    } else {
        logger.warn("bulrapi: could not register the whole scripting API under '{}'", kNamespace);
    }
}

} // namespace

void install() {
    std::lock_guard lock{gInstallMutex};
    if (gInstalled) {
        return;
    }
    gInstalled = true;
    // LegacyRemoteCall is a declared dependency (manifest.json) and the import
    // library is linked, so it is loaded before this mod: its registry is ready
    // here and the loader has already resolved the entry points.
    exportAll();
}

void uninstall() {
    std::lock_guard lock{gInstallMutex};
    if (gInstalled) {
        gInstalled = false;
    }
    if (bul::modalVisible()) {
        bul::closeModal();
    }
    // The namespace is left in place on purpose: a script may still hold the
    // imported function, and removing it would turn the next call into an error
    // inside the script engine instead of a no-op here.
}

bool exported() { return gExported.load(std::memory_order_relaxed); }

std::string lastError() {
    ScriptState&    target = state();
    std::lock_guard lock{target.mutex};
    return target.error;
}

} // namespace bulrapi
