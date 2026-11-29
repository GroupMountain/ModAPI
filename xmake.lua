includes("rules/*.lua")

add_rules("mode.debug", "mode.release")

add_repositories("liteldev-repo https://github.com/LiteLDev/xmake-repo.git")
add_repositories("groupmountain-repo https://github.com/GroupMountain/xmake-repo.git")

set_toolchains("clang-cl")

option("native_block_catalog")
    set_default("")
    set_showmenu(true)
    set_description("Path to the required 26.60.6-server.17 symbol catalog")
option_end()

option("gmlib_dir")
    set_default("")
    set_showmenu(true)
    set_description("Local GMLIB SDK directory (shared/ + static/); empty uses the remote package")
option_end()

local gmlib_dir = get_config("gmlib_dir")
if type(gmlib_dir) ~= "string" or gmlib_dir == "" then
    gmlib_dir = nil
else
    gmlib_dir = path.absolute(gmlib_dir)
end

add_requires("levilamina 26.60.5", {configs = {target_type = "server"}})
add_requires("zstr 1.0.8", "minizip-ng 4.0.9")
if gmlib_dir then
target("static")
    set_kind("phony")
    add_linkdirs(path.join(gmlib_dir, "static", "lib"), {public = true})
    add_includedirs(path.join(gmlib_dir, "static", "include"), {public = true})
    add_links("GMLIB", {public = true})
    add_packages("zstr", "minizip-ng", {public = true})
target("shared")
    set_kind("phony")
    add_linkdirs(path.join(gmlib_dir, "shared", "lib"), {public = true})
    add_includedirs(path.join(gmlib_dir, "shared", "include"), {public = true})
    add_links("GMLIB", {public = true})
else
    add_requires("gmlib 26.60.0")
end

if not has_config("vs_runtime") then
    set_runtimes("MD")
end

target("ModAPI")
    add_rules("linkrule")
    add_syslinks("delayimp")
    add_cxflags(
        "/EHsc",
        "/utf-8",
        "/W4",
        "/w44265",
        "/w44289",
        "/w44296", 
        "/w45263",
        "/w44738",
        "/w45204",
        "/we4297",
        "/O2",
        "/Ob3",
        "/GR-",
        "/Zo-"
    )
    add_defines(
        "NOMINMAX",
        "UNICODE",
        "_HAS_CXX23=1",
        "MODAPI_EXPORTS"
    )
    add_defines("LL_PLAT_S")  --TODO: check client compatibility
    add_packages("levilamina")
    if gmlib_dir then
        add_deps("static", "shared")
    else
        add_packages("gmlib")
    end
    set_optimize("aggressive")
    set_exceptions("none")
    set_kind("shared")
    set_languages("c++20")
    set_symbols("debug")
    add_files("src/**.cpp", "src/**.rc")
    add_includedirs("src", "include", "$(builddir)/config")
    add_headerfiles("src/**.h", "include/**.h", "$(builddir)/config/**.h")
    add_configfiles("$(projectdir)/include/(**.*.in)")
    set_configdir("$(builddir)/config")
    
    after_load(function (target)
        local version_info = import("scripts.get-version-info").get_version_info()
        target:set("configvar", "MODAPI_VERSION_MAJOR", version_info.major)
        target:set("configvar", "MODAPI_VERSION_MINOR", version_info.minor)
        target:set("configvar", "MODAPI_VERSION_PATCH", version_info.patch)
        if version_info.prerelease then
            target:set("configvar", "MODAPI_VERSION_PRERELEASE", version_info.prerelease)
        end
        os.exec("python ./scripts/header_file_patch.py \"" .. os.projectdir() .. "\" \"" .. path.join(target:pkgs()["levilamina"]:get("installdir"), "include") .. "\"")
    end)

    before_build(function (target) 
        os.exec("python ./scripts/include_correction.py ./ --internal include src build/config --silent")
        os.exec("python ./scripts/format_all.py --silent")
    end)

    after_build(function (target)
        local target_dir = path.join(os.projectdir(), "bin")
        if os.exists(target_dir) then os.rmdir(target_dir) end
        os.cp(target:targetfile(), path.join(target_dir, "dll", "ModAPI", "ModAPI.dll"))
        os.cp(target:symbolfile(), path.join(target_dir, "pdb", "ModAPI.pdb"))
        os.cp(path.join(target:targetdir(), path.basename(target:targetfile()) .. ".lib"), path.join(target_dir, "lib", "ModAPI.lib"))
        import("scripts.generate-manifest", { rootdir = os.projectdir() }).generate_manifest(
            path.join(target_dir, "dll", "ModAPI", "manifest.json"),
            {
                name = "ModAPI",
                entry = "ModAPI.dll",
                version = import("scripts.get-version-info").get_version_info().version_str,
                author = "GroupMountain",
                description = "Group Mountain Mod API",
                passive = is_mode("release")
            }
        )
        os.mkdir(path.join(target_dir, "include"))
        os.cp(path.join(os.projectdir(), "include", "**.h"), path.join(target_dir, "include"), { rootdir = path.join(os.projectdir(), "include") })
        os.cp(path.join(os.projectdir(), "build", "config", "**.h"), path.join(target_dir, "include"), { rootdir = path.join(os.projectdir(), "build", "config") })

    end)