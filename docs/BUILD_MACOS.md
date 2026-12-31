# Compiler sur macOS

## Dépendances

L'hôte inspecté est arm64. Xcode et Homebrew sont présents, mais les formules de build ci-dessous et qmake n'ont pas été détectés. Ce guide a été vérifié contre le projet et les scripts. La compilation et le lancement restent à effectuer après préparation de l'hôte.

| Composant | Usage |
| --- | --- |
| Xcode avec SDK macOS, Clang, make, Git | C++17, outils Apple, version depuis le tag 1.1 et Git. [Projet](../OpenRGB.pro#L15). |
| Qt 6 avec qmake, Qt Core/Gui/Widgets, outils Linguist | Compilation des formulaires et ressources, `lrelease` pour les traductions embarquées. [Projet](../OpenRGB.pro#L10). |
| pkgconf, libusb, HIDAPI | qmake résout `libusb-1.0` et préfère `hidapi-hotplug` si présent. Le repli sur `hidapi` permet le build sans ce support de hotplug. [Projet macOS](../OpenRGB.pro#L725), [choix HID](../OpenRGB.pro#L753). |
| `mbedtls@3` | Le projet appelle `brew --prefix mbedtls@3` et lie `mbedx509`, `mbedcrypto`, `mbedtls`. [Projet](../OpenRGB.pro#L765). |

Qt 6.8 cible macOS 12 ou ultérieur selon Qt. Le `10.15` du fichier projet ne suffit pas à garantir l'exécution sur cette version. Homebrew fournit sa version courante de Qt. Consigner le kit, le SDK et le minimum effectif du binaire pour chaque build. Les recettes Apple Silicon et Intel du dépôt utilisent des préfixes différents et le fichier projet bifurque sur l'architecture hôte. [Cible qmake](../OpenRGB.pro#L720), [branches d'architecture](../OpenRGB.pro#L788), [Qt 6.8 pour macOS](https://doc.qt.io/qt-6.8/macos.html), [Homebrew](https://docs.brew.sh/Installation.html).

## Build local Apple Silicon

Depuis la racine du dépôt, après avoir sélectionné un Xcode utilisable. Garder la version de Qt cohérente entre qmake, les outils de traduction et l'édition de liens.

```bash
eval "$(/opt/homebrew/bin/brew shellenv)"
brew install qt pkgconf libusb hidapi mbedtls@3
xcodebuild -version
xcrun --show-sdk-path
qmake -v
pkg-config --modversion libusb-1.0 hidapi
brew --prefix mbedtls@3
git describe --tags --always
openrgb_src="$(pwd -P)"
openrgb_build="$(mktemp -d "${TMPDIR:-/tmp}/openrgb-macos.XXXXXX")"
cd "$openrgb_build"
qmake "$openrgb_src/OpenRGB.pro"
make -j"$(sysctl -n hw.ncpu)"
file OpenRGB.app/Contents/MacOS/OpenRGB
otool -L OpenRGB.app/Contents/MacOS/OpenRGB
mkdir -p "$openrgb_build/config-smoke"
./OpenRGB.app/Contents/MacOS/OpenRGB --gui --nodetect --noautoconnect --config "$openrgb_build/config-smoke"
```

Le lancement vérifie l'ouverture de l'interface dans un répertoire de configuration isolé. `--nodetect` désactive le scan matériel de démarrage et `--noautoconnect` désactive la connexion automatique à un serveur local. Sur un Mac Intel, utiliser un shell et des dépendances x86_64 avec Homebrew sous `/usr/local`. Sur Apple Silicon, tester cette voie dans un environnement x86_64 cohérent si un livrable Intel est demandé. [Options CLI](../cli.cpp#L420), [configuration et scan](../cli.cpp#L449), [formule Qt](https://formulae.brew.sh/formula/qt), [outils de traduction](https://formulae.brew.sh/formula/qttools), [HIDAPI](https://formulae.brew.sh/formula/hidapi), [mbedTLS 3](https://formulae.brew.sh/formula/mbedtls%403).

## Variante CI et déploiement

La CI appelle `./scripts/build-macos.sh qt6 arm` ou `qt6 intel` depuis la racine. Elle décrit aussi des variantes Qt 5. Le script construit dans le dépôt, copie des frameworks supplémentaires pour la compatibilité Effects et lance `macdeployqt` avec une identité de signature `OpenRGB`. Pour le test local ci-dessus, le bundle peut utiliser les dépendances installées. Pour le distribuer, vérifier la résolution des frameworks et bibliothèques sur un Mac propre et la signature avec l'identité de distribution retenue. [CI arm64](../.gitlab-ci.yml#L620), [CI Intel](../.gitlab-ci.yml#L652), [script](../scripts/build-macos.sh#L12), [packaging](../scripts/build-macos.sh#L56), [déploiement Qt](https://doc.qt.io/qt-6.8/deployment.html).

## Résultat de phase 2

Le build de référence et le build corrigé ont utilisé Qt 5.15.19 arm64 avec qmake 3.1 et Apple Clang 21. Le lien du projet résout `mbedtls@3` par son préfixe Homebrew, même si une autre version de mbedTLS est liée dans `/opt/homebrew`. Le pilote HIDAPI standard est utilisé sur cet hôte. Consultez les commandes exécutées, la version effective des dépendances et les avertissements de déploiement dans le [rapport de phase 2](PHASE_2_REPORT.md).

Pour un essai isolé, définir aussi `XDG_CONFIG_HOME` dans un répertoire temporaire accessible en écriture. OpenRGB initialise son répertoire de configuration avant de traiter l'option `--config`. Le test GUI natif nécessite une session macOS qui peut accéder aux services de fenêtres.
