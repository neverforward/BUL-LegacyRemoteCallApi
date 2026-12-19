add_rules("mode.debug", "mode.release")

add_repositories("levimc-repo https://github.com/LiteLDev/xmake-repo.git")

-- BedrockUILib is a package served by this project's own xmake repository, so a
-- consumer runs `xmake f`/`xmake build` and xmake builds the library too.
add_repositories("neverforward-repo https://github.com/neverforward/xmake-repo.git")

-- Version is only set for releases: the release workflow exports BULRAPI_VERSION
-- from the git tag. Every other build reports 0.0.0 on purpose. The value is handed
-- to the modpacker explicitly, because its fallback is `git describe` and this
-- project does not have to be a git checkout (nor tagged).
local rapi_version = (os.getenv("BULRAPI_VERSION") or "0.0.0"):gsub("^v", "")
set_version(rapi_version)

-- This mod publishes BedrockUILib's widgets to script engines, and BedrockUILib is
-- a client-only library: there is no server build of this mod either.
option("target_type")
    set_default("client")
    set_showmenu(true)
    set_values("client", "server")
    set_description("BUL-LegacyRemoteCallApi is client-only, because BedrockUILib is")
option_end()

-- Where the BedrockUILib checkout lives. Only the tests need it: they compile the
-- library's model sources instead of linking its dll, like the library's own tests.
option("bul_dir")
    set_default("../BedrockUILib")
    set_showmenu(true)
    set_description("BedrockUILib checkout, for --tests=y builds only")
option_end()

option("tests")
    set_default(false)
    set_showmenu(true)
    set_description("Enable tests for the window document layer")
option_end()

-- The client target is LeviLamina 26.60.x; the range follows the 26.60 releases so
-- a new patch is picked up without editing this file.
add_requires("levilamina 26.60.*", {configs = {target_type = "client"}})
add_requires("bedrockuilib 26.60.2", {configs = {target_type = "client"}})
add_requires("levibuildscript")

-- LegacyRemoteCall, the way GMLIB does it: the package fetches the source and builds
-- the import library, so a consumer needs no checkout of its own. LSE 0.23.x loads
-- the same 0.23.0 build on the client.
add_requires("legacyremotecall", {configs = {target_type = "client"}})

if has_config("tests") then
    add_requires("gtest")
end

if not has_config("vs_runtime") then
    set_runtimes("MD")
end

local common_cxflags = {
    "/EHa",
    "/utf-8",
    "/W4",
    "/w44265",
    "/w44289",
    "/w44296",
    "/w45263",
    "/w44738",
    "/w45204",
}

local common_clang_flags = {
    "/EHs",
    "-Wno-microsoft-cast",
    "-Wno-invalid-offsetof",
    "-Wno-c++2b-extensions",
    "-Wno-microsoft-include",
    "-Wno-overloaded-virtual",
    "-Wno-ignored-qualifiers",
    "-Wno-missing-field-initializers",
    "-Wno-potentially-evaluated-expression",
    "-Wno-pragma-system-header-outside-header",
    {tools = {"clang_cl"}},
}

-- The BedrockUILib checkout. This runs while the project is being described, which
-- happens once before the configuration is applied and once after, so the option is
-- read with its default until a configuration exists.
local function bul_root()
    local configured = get_config("bul_dir")
    if configured and configured ~= "" then
        return configured
    end
    return path.join(os.projectdir(), "..", "BedrockUILib")
end

-- Public headers from src/ and src-client/, the version header BedrockUILib's own
-- build generated (first, so it wins over the checked-in fallback), and the import
-- library from the mode-matched build directory (the modpacker rule ships the dll,
-- the pdb and the manifest only).
local bul        = bul_root()
local bul_include = path.join(bul, "build", "generated")
local bul_src     = path.join(bul, "src")
local bul_client  = path.join(bul, "src-client")

target("BUL-LegacyRemoteCallApi")
    add_rules("@levibuildscript/linkrule")
    add_rules("@levibuildscript/modpacker", {modVersion = rapi_version})

    on_config(function (target)
        if (get_config("target_type") or "client") ~= "client" then
            raise("BUL-LegacyRemoteCallApi is a client-only mod: BedrockUILib has no server build. "
                .. "Configure it with: xmake f -m release --target_type=client -y")
        end
    end)

    if is_plat("windows") then
        add_defines("NOMINMAX", "UNICODE", "_HAS_CXX23=1")
        -- LegacyRemoteCall's header reports a bad argument with exceptions.
        set_exceptions("cxx")
        add_cxflags(common_cxflags)
        add_cxflags(common_clang_flags)
        set_toolchains("clang-cl")
    end
    add_packages("levilamina", "legacyremotecall", "bedrockuilib")
    set_kind("shared")
    set_languages("c++20")
    set_symbols("debug")

    add_includedirs("src")
    add_links("BedrockUILib")

    add_headerfiles("src/**.h")
    add_files("src/**.cpp")

    -- The script import layer: a plugin's
    -- require("mods/BUL-LegacyRemoteCallApi/lib/BedrockUILib.js") resolves against
    -- this mod's folder.
    after_build(function (target)
        local libdir = path.join(os.projectdir(), "lib")
        if os.isdir(libdir) then
            local outdir = path.join(os.projectdir(), "bin", target:name(), "lib")
            os.mkdir(outdir)
            os.cp(path.join(libdir, "*"), outdir)
            cprint("${bright green}[Mod Packer]: ${reset}script import layer -> " .. outdir)
        end
    end)

-- Tests for the window document layer (`src/script`): the document to widget tree
-- mapping, the theme document and the commands. The model half of BedrockUILib is
-- compiled in, so the test needs neither a dll nor a game.
--   xmake f -y -p windows -a x64 -m debug --target_type=client --tests=y --bul_dir=../BedrockUILib
--   xmake build BUL-LegacyRemoteCallApiTests && xmake run BUL-LegacyRemoteCallApiTests
if has_config("tests") then
    target("BUL-LegacyRemoteCallApiTests")
        set_kind("binary")
        set_default(false)
        set_languages("c++20")
        set_symbols("debug")
        add_packages("gtest", "levilamina")
        add_defines("LL_DEBUG", "BUL_TARGET_CLIENT", "BUL_BUILD")
        if is_plat("windows") then
            add_defines("NOMINMAX", "UNICODE")
            set_exceptions("none")
            add_cxflags(common_cxflags)
            add_cxflags(common_clang_flags)
            set_toolchains("clang-cl")
        end
        add_includedirs("src")
        add_includedirs(bul_include)
        add_includedirs(bul_src)
        add_includedirs(bul_client)
        add_files("src/script/**.cpp")
        add_files("src-test/**.cpp")
        add_files(path.join(bul_src, "**.cpp"))
end
