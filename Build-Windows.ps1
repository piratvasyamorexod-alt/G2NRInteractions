param([string]$Workspace = "")
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
if (!$Workspace) { $Workspace = Join-Path $root "_build" }
$template = Join-Path $Workspace "union-plugin-template"
$templateCommit = "42a8a0cb61a5390696cdbcfe1a918c9e1b25b6f8"
$build = Join-Path $Workspace "compiled"
$release = Join-Path $root "release"
$pluginVersion = "0.1.34.0"
New-Item -ItemType Directory -Force -Path $Workspace, $release | Out-Null
function Check($msg) { if ($LASTEXITCODE -ne 0) { throw "$msg (code $LASTEXITCODE)" } }
if (!(Test-Path (Join-Path $template ".git"))) {
  git clone --no-checkout --depth 1 https://github.com/Patrix9999/union-plugin-template.git $template
  Check "Failed to fetch Union template"
}
git -C $template cat-file -e "$templateCommit^{commit}" 2>$null
if ($LASTEXITCODE -ne 0) {
  git -C $template fetch --depth 1 origin $templateCommit
  Check "Failed to fetch pinned Union template"
}
git -C $template checkout --detach --force $templateCommit
Check "Failed to select pinned Union template"
git -C $template submodule update --init --recursive
Check "Failed to fetch Union dependencies"
foreach ($source in @("Plugin.ipp", "choice_panel.hpp", "choice_handoff.hpp", "choice_trace.hpp", "mouse_win32.hpp", "mouse_direct_input.hpp", "choice_mouse.hpp", "inventory_cursor.cur", "inventory_cursor.rc")) {
  Copy-Item (Join-Path $root "src/$source") (Join-Path $template "src/$source") -Force
}
$textureDir = Join-Path $template "vdf/_Work/Data/Textures/_Compiled"
New-Item -ItemType Directory -Force -Path $textureDir | Out-Null
Copy-Item (Join-Path $root "textures/G2NRIAX_SOLID-C.TEX") $textureDir -Force
Copy-Item (Join-Path $root "textures/G2NRI_CURSOR-C.TEX") $textureDir -Force
Copy-Item (Join-Path $root "textures/G2NRI_SPEECH-C.TEX") $textureDir -Force
foreach ($size in @(20, 24, 28, 34, 41, 47)) {
  Copy-Item (Join-Path $root "fonts/G2NRI_DIALOG$size.FNT") $textureDir -Force
  Copy-Item (Join-Path $root "fonts/G2NRI_DIALOG$size-C.TEX") $textureDir -Force
}
Copy-Item (Join-Path $root "fonts/OFL.txt") (Join-Path $template "vdf/_Work/G2NRI-FONT-LICENSE.TXT") -Force
$cmake = Join-Path $template "CMakeLists.txt"
$body = [IO.File]::ReadAllText($cmake)
$body = $body.Replace("project(UnionPlugin", "project(G2NRInteractions")
if ($body -notmatch "project\(G2NRInteractions") { throw "Upstream CMake file changed" }
$body += "`r`n" + 'target_compile_options(G2NRInteractions PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/utf-8>")' + "`r`n"
$body += "target_sources(G2NRInteractions PRIVATE src/inventory_cursor.rc)`r`n"
[IO.File]::WriteAllText($cmake, $body)
cmake -S $template -B $build -G "Visual Studio 17 2022" -A Win32 -DGOTHIC_API_G2A=ON "-DPROJECT_VERSION=$pluginVersion"
Check "CMake configure failed"
cmake --build $build --config Release --parallel 2
Check "C++ or VDF build failed"
$vdf = Join-Path $build "vdf/G2NRInteractions.vdf"
if (!(Test-Path $vdf)) { throw "VDF not found at $vdf" }
Copy-Item $vdf (Join-Path $release "G2NRInteractions.vdf") -Force
Write-Host "Build succeeded, VDF in release/"
