# Compiler pour Windows 11 x64

Pour le développement local avec Debug, Release et le banc de régression, suivre le [guide VS Code](DEVELOPMENT_WINDOWS_VSCODE.md). La recette ci-dessous reprend la construction du paquet Release de la CI.

## Kit de référence

Utiliser un hôte Windows ou un runner Windows x64. La CI du dépôt est la référence pour reproduire le kit **Qt 6.8.3, MSVC 2022 x64**. Une variante Qt 5.15.0 / MSVC 2019 existe dans la CI. Aucun build Windows n'a été exécuté pendant l'audit. [CI x64](../.gitlab-ci.yml#L541), [variante Qt 5](../.gitlab-ci.yml#L580), [plateformes Qt 6.8](https://doc.qt.io/qt-6.8/windows.html).

- Git avec historique et tag `release_1.1`, Visual Studio 2022 Build Tools avec MSVC x64 et SDK Windows, Qt 6.8.3 MSVC x64 avec qmake, Widgets, outils de traduction et `windeployqt`, plus `jom` pour le script du dépôt. Le script attend les exécutables Qt sous `C:\Qt\6.8.3\msvc2022_64\bin`, `jom` sous `C:\Qt\jom` et une installation Build Tools à l'emplacement codé à la ligne 60. La CI downstream installe les paquets Qt d'OpenRGB. [Version](../OpenRGB.pro#L28), [script](../scripts/build-windows.bat#L38), [CI downstream](../.gitlab-ci.yml#L565).
- Le dépôt fournit les bibliothèques x64 de HIDAPI hotplug, libusb 1.0.27, mbedTLS 3.2.1 et PawnIOLib. Le projet lie aussi Winsock et IP Helper du SDK Windows. Sa recette de copie place les DLL de HIDAPI, libusb, PawnIOLib et les modules PawnIO dans le répertoire de sortie. L'installation du pilote PawnIO concerne les chemins bas niveau concernés, notamment SMBus. Le détecteur AURA cible ouvre le chemin via HIDAPI. [Liaison](../OpenRGB.pro#L388), [copie](../OpenRGB.pro#L455), [détecteur Aura](../Controllers/AsusAuraUSBController/AsusAuraUSBController/AsusAuraUSBControllerDetect.cpp#L89), [diagnostic PawnIO](../DetectionManager.cpp#L55).
- Installer le runtime Microsoft Visual C++ v14 x64 sur l'hôte de test selon le kit utilisé. Le script de déploiement omet le runtime MSVC et copie aussi Qt OpenGL et Core5Compat pour la compatibilité du package avec Effects. Les tests de ce fork s'exécutent avec aucun plugin Effects installé. [Déploiement du script](../scripts/build-windows.bat#L81), [déploiement Qt](https://doc.qt.io/qt-6.8/windows-deployment.html), [runtime Microsoft](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist).

## Construire et vérifier

Dans `cmd.exe`, depuis la racine du clone muni d'un kit compatible avec les chemins du script.

```bat
git describe --tags --always
scripts\build-windows.bat 6.8.3 2022 64 symbols
```

Le script configure qmake en release, exécute jom puis déploie Qt et renomme le dossier de sortie en `OpenRGB Windows 64-bit`. L'argument `symbols` demande les PDB. Si le kit est installé ailleurs, exécuter les mêmes étapes depuis un **x64 Native Tools Command Prompt for VS 2022**, avec le dossier `bin` du Qt choisi en tête du PATH et jom disponible. `release` est le répertoire de sortie release du projet. [Options et build](../scripts/build-windows.bat#L19), [sortie](../scripts/build-windows.bat#L99), [DESTDIR Windows](../OpenRGB.pro#L438).

```bat
where qmake
qmake -v
where cl
where jom
qmake OpenRGB.pro CONFIG-=debug_and_release CONFIG+=release CONFIG+=force_debug_info
jom
windeployqt --release --no-compiler-runtime release\OpenRGB.exe
dumpbin /headers release\OpenRGB.exe
dumpbin /dependents release\OpenRGB.exe
```

Utiliser le répertoire produit par la recette choisie. Vérifier la machine x64, les DLL du projet, le plugin de plateforme Qt et le démarrage sur Windows 11 avec une configuration propre. Le premier lancement utilise un chemin de configuration isolé et désactive la détection initiale et la connexion automatique à un serveur local. La détection physique constitue une étape distincte du [plan de test](TEST_PLAN.md). [Options CLI](../cli.cpp#L420), [configuration isolée](../cli.cpp#L449).

```bat
set "APPDATA=%TEMP%\OpenRGB-audit-clean"
mkdir "%APPDATA%\OpenRGB"
"OpenRGB Windows 64-bit\OpenRGB.exe" --gui --nodetect --noautoconnect --config "%APPDATA%\OpenRGB"
```

Exécuter ces commandes dans une fenêtre `cmd.exe` dédiée et la fermer à la fin de l’essai. La redirection de `APPDATA` isole les lectures effectuées avant le traitement de `--config`.

## Qualification de phase 2

La procédure sur la carte B660-F couvre la collecte des diagnostics HID, les transitions de mode, l'éditeur, la persistance et le repérage physique des trois prises. [Validation Windows 11](WINDOWS_VALIDATION.md).
