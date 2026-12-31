[CmdletBinding()]
param(
    [ValidateSet('Build', 'Clean', 'Rebuild', 'Deploy', 'PrepareLaunch', 'Test')]
    [string]$Action = 'Build',

    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug'
)

$ErrorActionPreference = 'Stop'
$workspace = Split-Path -Parent $PSScriptRoot

# Les chemins non ASCII produisent des Makefiles illisibles pour jom
# et des chemins de ressources incompatibles avec le XML de rcc.
if ($Action -ne 'Clean' -and $workspace -match '[^\x00-\x7F]') {
    $workspaceName = Split-Path -Leaf $workspace
    if ($workspaceName -match '[^\x00-\x7F]') {
        throw 'Utilisez un nom de dossier de dépôt sans accents pour qmake.'
    }
    $drive = if ($Action -eq 'Test') { 'T:' } elseif ($Configuration -eq 'Release') { 'P:' } else { 'O:' }
    & subst.exe $drive (Split-Path -Parent $workspace)
    if ($LASTEXITCODE -ne 0) {
        throw "Impossible d'utiliser le lecteur temporaire $drive pour compiler OpenRGB."
    }

    $originalQtRoot = $env:OPENRGB_QT_ROOT
    try {
        $mappedWorkspace = "$drive\$workspaceName"
        if ($originalQtRoot -and $originalQtRoot.StartsWith("$workspace\", [StringComparison]::OrdinalIgnoreCase)) {
            $env:OPENRGB_QT_ROOT = $mappedWorkspace + $originalQtRoot.Substring($workspace.Length)
        }
        & "$mappedWorkspace\scripts\windows-workspace.ps1" $Action $Configuration
    } finally {
        $env:OPENRGB_QT_ROOT = $originalQtRoot
        & subst.exe $drive /D
    }
    return
}

$windowsBuild = Join-Path $workspace '.build/windows'
$configurationName = $Configuration.ToLowerInvariant()
$buildDirectory = Join-Path $windowsBuild $configurationName
$target = 'OpenRGB'
if ($Action -eq 'Test') {
    $buildDirectory = Join-Path $windowsBuild 'regression'
    $configurationName = 'debug'
    $target = 'OpenRGBPhase2Tests'
}

function Invoke-Tool {
    param([string]$Executable, [string[]]$Arguments)

    & $Executable @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$(Split-Path -Leaf $Executable) a échoué (code $LASTEXITCODE)."
    }
}

if ($Action -in 'Clean', 'Rebuild') {
    # Refuse les redirections du dossier de build avant toute suppression.
    foreach ($directory in @((Join-Path $workspace '.build'), $windowsBuild, $buildDirectory)) {
        if (Test-Path -LiteralPath $directory) {
            $item = Get-Item -LiteralPath $directory -Force
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
                throw "Dossier de compilation redirigé : $directory"
            }
        }
    }
    if (Test-Path -LiteralPath $buildDirectory) {
        $resolvedBuild = (Resolve-Path -LiteralPath $buildDirectory).ProviderPath
        $resolvedRoot = (Resolve-Path -LiteralPath $windowsBuild).ProviderPath
        if ((Split-Path -Parent $resolvedBuild) -ne $resolvedRoot) {
            throw "Dossier de compilation hors de l'espace prévu : $resolvedBuild"
        }
        Remove-Item -LiteralPath $resolvedBuild -Recurse -Force
    }
    if ($Action -eq 'Clean') {
        return
    }
}

$qtRoot = $env:OPENRGB_QT_ROOT
if (-not $qtRoot) {
    $qtRoot = Join-Path $windowsBuild 'tools/qt-official'
}
$qtBin = Join-Path $qtRoot 'bin'
$qmake = Join-Path $qtBin 'qmake.exe'
$deploy = Join-Path $qtBin 'windeployqt.exe'
if (-not (Test-Path -LiteralPath $qmake) -or -not (Test-Path -LiteralPath $deploy)) {
    throw 'Qt 6.8.3 MSVC 2022 x64 introuvable. Consultez docs/DEVELOPMENT_WINDOWS_VSCODE.md.'
}
$qtVersion = & $qmake -query QT_VERSION
$qtSpec = & $qmake -query QMAKE_XSPEC
$qtArch = Select-String -LiteralPath (Join-Path $qtRoot 'mkspecs/qconfig.pri') -Pattern '^QT_ARCH\s*=\s*x86_64\s*$'
if ($LASTEXITCODE -ne 0 -or $qtVersion -ne '6.8.3' -or $qtSpec -ne 'win32-msvc' -or -not $qtArch) {
    throw 'Le kit doit fournir Qt 6.8.3 et le mkspec win32-msvc.'
}
if ($configurationName -eq 'debug' -and -not (Test-Path -LiteralPath (Join-Path $qtBin 'Qt6Cored.dll'))) {
    throw 'Le kit Qt doit inclure ses bibliothèques Debug (Qt6Cored.dll).'
}

$vswhere = Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Microsoft Visual Studio/Installer/vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    throw 'vswhere.exe introuvable. Installez Visual Studio 2022 Build Tools.'
}
$vsRoot = & $vswhere -latest -products '*' -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vcvars = if ($vsRoot) { Join-Path $vsRoot 'VC/Auxiliary/Build/vcvars64.bat' }
if (-not $vcvars -or -not (Test-Path -LiteralPath $vcvars)) {
    throw 'MSVC v143 x64 introuvable. Installez Visual Studio 2022 Build Tools et le SDK Windows.'
}
$environment = & $env:ComSpec /d /c ('call "{0}" >nul && set' -f $vcvars)
if ($LASTEXITCODE -ne 0) {
    throw "L'initialisation de MSVC x64 a échoué."
}
foreach ($line in $environment) {
    if ($line -match '^([^=]+)=(.+)$' -and [Environment]::GetEnvironmentVariable($Matches[1]) -ne $Matches[2]) {
        [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process')
    }
}
$env:PATH = "$qtBin;$env:PATH"

$executable = Join-Path $buildDirectory "$configurationName/$target.exe"
if ($Action -in 'Build', 'Rebuild', 'PrepareLaunch', 'Test') {
    New-Item -ItemType Directory -Force -Path $buildDirectory | Out-Null
    Push-Location -LiteralPath $buildDirectory
    try {
        $arguments = @(
            (Join-Path $workspace 'OpenRGB.pro').Replace('\', '/'), '-spec', 'win32-msvc',
            'CONFIG-=debug_and_release', 'CONFIG-=debug_and_release_target', "CONFIG+=$configurationName",
            'QMAKE_PROJECT_DEPTH=0'
        )
        if ($Action -eq 'Test') {
            $arguments += 'CONFIG+=phase2_regression'
        }
        Invoke-Tool $qmake $arguments

        $jom = Join-Path $windowsBuild 'tools/jom/jom.exe'
        if (Test-Path -LiteralPath $jom) {
            Invoke-Tool $jom @('-j', '6')
        } else {
            Invoke-Tool 'nmake.exe' @('/NOLOGO')
        }
    } finally {
        Pop-Location
    }
}

if ($Action -in 'Deploy', 'PrepareLaunch', 'Test') {
    if (-not (Test-Path -LiteralPath $executable)) {
        throw "Exécutable introuvable : $executable. Compilez d'abord la configuration $configurationName."
    }
    Invoke-Tool $deploy @(
        "--$configurationName", '--no-compiler-runtime', '--no-translations',
        '--no-system-d3d-compiler', '--no-opengl-sw', $executable
    )
}

if ($Action -eq 'PrepareLaunch') {
    if (Get-Process -Name OpenRGB -ErrorAction SilentlyContinue) {
        throw "Quittez d'abord l'instance OpenRGB en cours, y compris depuis la zone de notification."
    }
    New-Item -ItemType Directory -Force -Path (Join-Path $windowsBuild 'appdata/OpenRGB') | Out-Null
}

if ($Action -eq 'Test') {
    $env:QT_QPA_PLATFORM_PLUGIN_PATH = Join-Path $qtRoot 'plugins/platforms'
    Invoke-Tool $executable @('-platform', 'offscreen')
    Invoke-Tool $executable @('-platform', 'offscreen', 'PROFILE-001-LOOPBACK')
    Invoke-Tool $executable @('-platform', 'offscreen', 'THREAD-003-SERVER')
}
