# Développer OpenRGB Enhanced avec VS Code sous Windows

## 1. Ouvrir le dépôt

Dans VS Code, choisissez **Fichier → Ouvrir le dossier** et sélectionnez le dossier OpenRGB qui contient `OpenRGB.pro`. Depuis un terminal déjà dans ce dossier, la commande équivalente est `code .`. Ouvrez ensuite **Terminal → Nouveau terminal**.

```powershell
git status --short --branch
git rev-parse --short=8 HEAD
git describe --tags --always
```

Le point de reprise de la phase 3 est `feature/b660f-enhanced` à `4dc4cf99`, issu de `a162efbd`. Git 2.56.1 x64 et VS Code 1.151.1 x64 étaient déjà présents sur ce poste.

## 2. Vérifier ou reproduire le kit

Le workflow utilise Visual Studio 2022 Build Tools 17.14 avec MSVC v143 x64 et le SDK Windows 11 `10.0.26100.0`, Qt `6.8.3` **MSVC 2022 x64** avec ses bibliothèques Debug et Release, et l’extension VS Code `ms-vscode.cpptools` pour le débogueur natif `cppvsdbg`. Les imports x64 de HIDAPI, libusb, mbedTLS et PawnIOLib sont fournis dans le dépôt. Le runtime Visual C++ x64 était déjà installé. [Compilation OpenRGB](../Documentation/Compiling.md#Windows), [kit de CI](../.gitlab-ci.yml), [plateformes Qt](https://doc.qt.io/qt-6.8/windows.html).

Vérifiez les outils depuis la racine du dépôt.

```powershell
git --version
code --version
code --list-extensions --show-versions | Select-String 'ms-vscode.cpptools'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
& $vswhere -latest -products '*' -version '[17.0,18.0)' -property installationVersion
& .\.build\windows\tools\qt-official\bin\qmake.exe -v
& .\.build\windows\tools\jom\jom.exe /VERSION
```

Sur un autre poste, installez la charge de travail **Développement Desktop en C++** du programme d’installation de Visual Studio 2022 Build Tools avec MSVC v143 x64/x86 et le SDK Windows 11 26100. Acceptez la recommandation C/C++ dans VS Code ou exécutez `code --install-extension ms-vscode.cpptools`. L’installation de Build Tools peut demander une validation UAC. [Versions de Visual Studio 2022](https://learn.microsoft.com/visualstudio/releases/2022/release-history), [débogage MSVC dans VS Code](https://code.visualstudio.com/docs/cpp/config-msvc).

Le kit Qt de la CI fournit uniquement les DLL Release. Pour disposer également de Qt Debug, ce poste utilise les archives officielles Qt du même kit. Pour les récupérer dans le dossier local ignoré par Git, exécutez les commandes suivantes depuis la racine. Si vous avez déjà installé ce kit via Qt Online Installer, vous pouvez définir `OPENRGB_QT_ROOT` vers son dossier `msvc2022_64` avant d’ouvrir VS Code. qmake et les DLL doivent provenir du même kit. [Index public Qt 6.8.3](https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_683/qt6_683/Updates.xml), [kit Qt utilisé par la CI](https://gitlab.com/OpenRGBDevelopers/OpenRGB-Qt-Packages).

```powershell
$setup = New-Item -ItemType Directory -Force .build\windows\setup
$qt = New-Item -ItemType Directory -Force .build\windows\tools\qt-official
$package = 'https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_683/qt6_683/qt.qt6.683.win64_msvc2022_64/6.8.3-0-202503201308'
foreach ($module in 'qtbase', 'qttools', 'qtsvg') {
    $archive = Join-Path $setup.FullName "$module.7z"
    $name = "$module-Windows-Windows_11_23H2-MSVC2022-Windows-Windows_11_23H2-X86_64.7z"
    curl.exe --fail --location --output $archive "$package$name"
    if ($LASTEXITCODE) { throw "Échec du téléchargement $module" }
    tar.exe -xf $archive -C $qt.FullName
    if ($LASTEXITCODE) { throw "Échec de l'extraction $module" }
}
```

Le script utilise jom 1.1.4 s’il est disponible à `.build/windows/tools/jom/jom.exe` et utilise le `nmake.exe` de MSVC sinon. Pour reproduire la compilation parallèle sur ce poste, extrayez le fichier `jom.zip` du [dépôt de paquets OpenRGB](https://gitlab.com/OpenRGBDevelopers/OpenRGB-Qt-Packages) dans `.build/windows/tools/jom`.

Comme le chemin du clone contient un accent, le script utilise temporairement les lecteurs `O:` pour Debug, `P:` pour Release et `T:` pour le banc. Il retire le lecteur à la fin de la tâche. Le débogueur associe les chemins Debug à ceux du dossier ouvert dans VS Code. Sur un chemin composé de caractères ASCII, le script utilise directement le dossier du dépôt.

## 3. Compiler et préparer les DLL

| Action | Dans VS Code | Exécutable |
| --- | --- | --- |
| Compiler Debug | **Ctrl+Maj+B** | `.build/windows/debug/debug/OpenRGB.exe` |
| Compiler Release | **Terminal → Exécuter la tâche → OpenRGB — Compiler Release** | `.build/windows/release/release/OpenRGB.exe` |
| Nettoyer ou recompiler de zéro | **OpenRGB — Nettoyer** ou **OpenRGB — Recompiler entièrement**, puis choisir la configuration | Dossier de la configuration sélectionnée |
| Copier les DLL et plugins Qt requis | **OpenRGB — Préparer les DLL**, puis choisir la configuration déjà compilée | À côté de l’exécutable |
| Compiler et lancer le banc simulé | **OpenRGB — Compiler et exécuter les régressions** | `.build/windows/regression/debug/OpenRGBPhase2Tests.exe` |

Voici les commandes équivalentes. Chaque tâche charge MSVC x64 via `vswhere` et `vcvars64.bat`. La politique `RemoteSigned` s’applique uniquement à ce processus PowerShell. Le nettoyage efface le dossier de compilation sélectionné sous `.build/windows`. Les sources, le kit, les configurations et la sauvegarde se trouvent en dehors de ce dossier. [Outils C++ en ligne de commande](https://learn.microsoft.com/cpp/build/building-on-the-command-line?view=msvc-170), [déploiement Qt](https://doc.qt.io/qt-6.8/windows-deployment.html).

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\scripts\windows-workspace.ps1 Build Debug
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\scripts\windows-workspace.ps1 Build Release
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\scripts\windows-workspace.ps1 Deploy Release
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\scripts\windows-workspace.ps1 Test
```

Lisez les erreurs et avertissements dans le terminal de la tâche. Dans **Problèmes**, cliquez sur un diagnostic MSVC pour ouvrir le fichier correspondant. Le banc démarre avec la plateforme Qt `offscreen`, puis exécute séparément les deux cas réseau de phase 2.3 sur `127.0.0.1`. Une erreur de compilation, de déploiement ou de test fait échouer la tâche. Comparez le résultat avec le [plan de test](TEST_PLAN.md).

## 4. Lancer et déboguer sans détection

1. Quittez OpenRGB officiel, y compris via son icône près de l’horloge. Vérifiez dans PowerShell avec `Get-Process OpenRGB -ErrorAction SilentlyContinue`. La tâche de lancement détecte également une instance existante.
2. Ouvrez **Exécuter et déboguer** et sélectionnez **OpenRGB Debug — sans détection**. Appuyez sur **F5** pour compiler, déployer et lancer avec le débogueur. **Ctrl+F5** lance la même configuration sans débogueur.
3. Pour poser un point d’arrêt, ouvrez par exemple `ResourceManager.cpp`, trouvez le début de `ResourceManager::Initialize` et cliquez dans la marge à gauche d’une instruction exécutable. Vous pouvez aussi appuyer sur **F9** sur cette ligne. Relancez avec **F5**. Quand l’exécution s’arrête, **F10** avance d’une instruction, **F11** entre dans un appel et **F5** reprend. Le volet **Variables** affiche les valeurs locales.
4. Pour arrêter, utilisez **Quitter** dans l’application ou la zone de notification. **Maj+F5** met fin à la session de débogage. Attendez la disparition du processus avant un nouveau lancement.
5. Pour tester une modification, enregistrez le fichier, quittez l’instance active, puis recommencez avec **Ctrl+Maj+B**, **F5** ou la tâche de régression selon le cas.

Le lanceur redirige `APPDATA` pour son processus, puis passe explicitement `--config`. Le code ouvre le dossier global relatif à `APPDATA` avant d’interpréter cet argument. `--config chemin` attend un dossier existant et `--localconfig` sélectionne le répertoire de travail. `--gui` ouvre l’interface, `--nodetect` désactive la détection initiale, `--noautoconnect` désactive la connexion automatique au serveur local, `--loglevel 6 -v` augmente la verbosité et `--version` affiche le commit intégré. La commande **Rescan Devices** déclenche une détection manuelle. Attendez l’accord pour les essais physiques avant de l’utiliser. [Options CLI](../cli.cpp), [initialisation de la configuration](../ResourceManager.cpp).

Les logs du fork se trouvent dans `.build/windows/appdata/OpenRGB/logs`. Consultez aussi la console de logs d’OpenRGB. Depuis un terminal à la racine, la commande suivante affiche le fichier le plus récent.

```powershell
Get-ChildItem .build\windows\appdata\OpenRGB\logs -File |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 1 |
    Get-Content -Tail 60
```

## 5. Lancer en administrateur et revenir à la version officielle

Depuis le terminal du dépôt, ouvrez un PowerShell administrateur avec `Start-Process powershell.exe -Verb RunAs -WorkingDirectory (Get-Location).Path`. Acceptez l’invite UAC si vous souhaitez lancer le fork avec les mêmes droits que l’installation officielle. Après avoir compilé et déployé **Release**, tapez ces commandes dans le terminal administrateur pour ouvrir le fork sans détection.

```powershell
if (Get-Process OpenRGB -ErrorAction SilentlyContinue) { throw 'Quittez OpenRGB avant de continuer.' }
$env:APPDATA = (New-Item -ItemType Directory -Force .build\windows\appdata).FullName
$config = (New-Item -ItemType Directory -Force (Join-Path $env:APPDATA 'OpenRGB')).FullName
$exe = (Resolve-Path .build\windows\release\release\OpenRGB.exe).Path
& $exe --gui --nodetect --noautoconnect --config $config --loglevel 6 -v
```

Une fois l’application fermée, vérifiez le commit dans ce même terminal avec `Start-Process -NoNewWindow -Wait -FilePath $exe -ArgumentList '--version'`. Comparez la ligne **Git Commit ID** à `git rev-parse HEAD`.

Pour déboguer plus tard avec élévation, ouvrez VS Code **en tant qu’administrateur**, ouvrez le même dépôt et choisissez la configuration F5 ci-dessus. Pour revenir à OpenRGB officiel, quittez le fork, fermez le terminal administrateur utilisé pour le fork et ouvrez votre raccourci habituel depuis Windows. Le raccourci retrouve `%APPDATA%\OpenRGB`, le dossier de l’installation officielle. Une sauvegarde de ce dossier, vérifiée fichier par fichier, se trouve dans `.build/windows/backups/20261231-213255/OpenRGB`. Pour renouveler la copie, quittez OpenRGB et exécutez depuis la racine dans un terminal habituel.

```powershell
$backup = New-Item -ItemType Directory -Path (Join-Path '.build\windows\backups' (Get-Date -Format 'yyyyMMdd-HHmmss'))
Copy-Item -LiteralPath (Join-Path $env:APPDATA 'OpenRGB') -Destination $backup.FullName -Recurse
```

## 6. Enregistrer et récupérer du code avec Git

Relevez d’abord les changements et ajoutez uniquement les fichiers voulus. Pour cette préparation d’environnement, par exemple.

```powershell
git status --short --branch
git diff
git add -- .gitignore .vscode scripts/windows-workspace.ps1 OpenRGB.pro tests/Phase2Regression.cpp docs/BUILD_WINDOWS.md docs/DEVELOPMENT_WINDOWS_VSCODE.md docs/TEST_PLAN.md docs/WINDOWS_VALIDATION.md
git diff --cached --check
git commit -m "Prepare Windows development and regression workflow"
```

Pour consulter les nouvelles modifications puis intégrer uniquement une avance directe de la branche distante, enregistrez ou mettez de côté vos changements locaux, puis lancez les commandes suivantes.

```powershell
git fetch origin
git log --oneline HEAD..origin/feature/b660f-enhanced
git pull --ff-only origin feature/b660f-enhanced
```

## 7. Qualification sur ce poste et premier essai physique

Sur Windows 11 x64 (build `26300.10251`), les deux exécutables sont x64 et affichent `1.1+ (git202)`, commit `4dc4cf990735045d33cbbd6b25b55130955f7c99`. Les DLL ont été déployées pour les deux variantes. Le CLI et l’ouverture puis la fermeture de la fenêtre Qt ont réussi avec la détection et la connexion automatique désactivées. Les journaux du test se trouvent dans `.build/windows/qualification`.

Le banc Windows hors écran et ses deux sessions de bouclage sont passés. La fixture Aura est compilée uniquement dans `OpenRGBPhase2Tests.exe`. Le portage du banc ajoute le verrou de fichier natif pour P1 et la liaison à Shell32. Les journaux `.build/windows/*-compile.log` et `.build/windows/*-vscode.log` conservent les diagnostics MSVC, dont les avertissements de conversion et le conflit de bibliothèques d’exécution `LNK4098` en Debug.

Le registre Windows identifie `ROG STRIX B660-F GAMING WIFI` et l’inventaire Plug-and-Play confirme la présence de `VID_0B05&PID_19AF`. Le firmware Aura, la page HID, l’usage et le mappage physique restent à relever dans les logs après autorisation.

Le propriétaire a confirmé que l’édition de zone réagit sur la B660-F et que sa vue LED s’affiche en Direct. Le [relevé sur matériel](WINDOWS_VALIDATION.md#premier-retour-sur-matériel--phase-3) donne le contexte de cet essai.

1. Terminez d’abord la qualification logicielle et quittez les autres logiciels d’éclairage. Hors tension, identifiez les prises par leur sérigraphie et préparez les petits rubans ARGB 5 V de consommation connue suivant le manuel. [Manuel ASUS, p. 1-14](https://dlcdnets.asus.com/pub/ASUS/mb/LGA1700/ROG%20STRIX%20B660-F%20GAMING%20WIFI/E19230_ROG_STRIX_B660-F_GAMING_WIFI_UM_WEB.pdf#page=28).
2. Une fois l’accord donné, commencez par **H1, première détection uniquement**. Ouvrez la Release avec le dossier isolé et retirez seulement `--nodetect` de la commande de la section 5. Attendez la fin du scan et relevez le résultat avant toute autre action.
3. Après revue, reprenez H1 pour le repérage des prises, puis poursuivez les cas pertinents de [WINDOWS_VALIDATION.md](WINDOWS_VALIDATION.md), un à la fois. Attendez la fin de chaque détection ou chargement avant l’étape suivante. Les scénarios qui font se chevaucher redétection, chargement de profil ou mises à jour continues sont reportés avec THREAD-001 et THREAD-002. [Rapport de phase 2.3](PHASE_2_3_REPORT.md).
