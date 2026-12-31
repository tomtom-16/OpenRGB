# Rapport de phase 2

Branche locale `feature/b660f-enhanced`, issue de `a162efbd79b7cf56871ff06a8508844921ed0bf5`. La branche `master` conserve cette référence. Les sept fichiers de l'audit ont été archivés dans le commit `f0b850ed` avant les correctifs. La branche de développement reste locale.

## Changements

| Commit | Résultat et cas associés |
| --- | --- |
| `6291eae1` | Handle HID et adaptateur Aura sous propriété unique. Le détecteur abandonne les initialisations dont les lectures requises ou le passage initial en Direct échouent. Le firmware et les descriptions de canaux disposent d'un traitement facultatif. Les journaux indiquent VID/PID, résultat, firmware, topologie, canaux, tailles, flags et transitions de mode. Les erreurs d'écriture Direct sont espacées d'au moins cinq secondes par contrôleur. D1, D2 et R1. |
| `f98cf100` | Le bouton et le clic vérifient la même sélection et les mêmes capacités. Une zone configurable reste éditable en Static et Off. Le bouton « Edit Device » conserve sa restriction au mode par LED. Les dialogues sont rattachés à la page ou à la fenêtre et invalidés sur les changements de topologie ou de liste concernés. Les motifs de refus figurent dans les logs de niveau debug. Q1, Q2, Q3 et X1. |
| `c445ecd8` | Le plafond partagé s'applique au couple PID `19AF` et nom DMI `ROG STRIX B660-F GAMING WIFI` reconnu par le pilote ASUS. Le contrôle porte sur les connecteurs ARGB. Les bornes individuelles sérialisées restent à 500 et les restaurations valides appliquent les diminutions avant les augmentations. Le redimensionnement préserve les couleurs dont l'index reste valide dans chaque zone. C1, C2 et R1. [Manuel ASUS, p. 1-14](https://dlcdnets.asus.com/pub/ASUS/mb/LGA1700/ROG%20STRIX%20B660-F%20GAMING%20WIFI/E19230_ROG_STRIX_B660-F_GAMING_WIFI_UM_WEB.pdf#page=28) |
| `be6ec0bf` | Le chemin commun de construction et de diagnostic couvre aussi Ryuo, Ryujin et les anciennes variantes Strix LC. Ces adaptateurs utilisent la même gestion du handle et conservent leurs zones fixes. D1 et X1. |
| `cb7efb3d`, `f653ad13` | La page Qt accepte une liste de modes vide et recalcule « Edit Device » dès que le changement de mode a été appliqué. Q1 et X1. |
| `1860c160` | Banc de régression qmake sans transport physique, qui utilise les vrais adaptateurs, la persistance et les widgets de production. |

Les commandes et adresses Aura utilisent les chemins existants. La longueur des réponses est contrôlée avant lecture des champs et les écritures de couleur matérielle hors capacité du rapport sont refusées. Les logs de découverte sont émis à l'initialisation et lors des reconfigurations. Les écritures Direct réussies ne produisent pas de log par trame.

## Kit et compilation macOS

| Élément | Valeur constatée |
| --- | --- |
| Architecture et système | Apple Silicon arm64, macOS 27.3 build `26C62`, SDK macOS 27.3 |
| Compilation | Apple Clang 21.0.0 `clang-2100.5.3.3`, GNU Make 3.81 |
| Qt et qmake | Qt 5.15.19, qmake 3.1, Qt Widgets et outils Linguist du même kit |
| Dépendances | pkgconf 3.0.11, HIDAPI 0.16.0, libusb 1.0.30 et mbedTLS 3.6.8 (`mbedtls@3`) |

Le projet prévoit aussi Qt 6. Le [guide Windows](BUILD_WINDOWS.md) fixe le kit Qt 6.8.3 avec MSVC 2022 x64 pour la prochaine campagne.

Les dépendances Qt, HIDAPI, libusb, pkgconf et mbedTLS étaient absentes au départ. Les commandes d'installation exécutées étaient `brew install qt@5 hidapi libusb mbedtls pkgconf` puis `env HOMEBREW_NO_AUTO_UPDATE=1 brew install mbedtls@3`. La première a aussi installé mbedTLS 4, qui coexiste avec la version 3. La première tentative d'installation de mbedTLS 3 a rencontré un verrou Homebrew. La relance après la fin des installations a réussi et le lien a utilisé les bibliothèques de `/opt/homebrew/opt/mbedtls@3`. Homebrew signale que Qt 5 est déprécié.

Commandes de référence, exécutées avant les corrections du code sur `a162efbd`.

```sh
mkdir -p /private/tmp/openrgb-phase2/reference
cd /private/tmp/openrgb-phase2/reference
export PATH="/opt/homebrew/opt/qt@5/bin:/opt/homebrew/bin:$PATH"
qmake -v
pkg-config --modversion libusb-1.0 hidapi
brew list --versions qt@5 hidapi libusb mbedtls@3 pkgconf
qmake /Users/thomasbeuraert/Documents/OpenRGB/OpenRGB.pro > qmake.log 2>&1
make -j8 > build.log 2>&1
file OpenRGB.app/Contents/MacOS/OpenRGB
xcrun vtool -show-build OpenRGB.app/Contents/MacOS/OpenRGB
otool -L OpenRGB.app/Contents/MacOS/OpenRGB
```

La référence a compilé et produit un exécutable Mach-O arm64 `1.1+ (git183)`. Le lien a annoncé macOS 11.0 comme cible effective et a signalé que les bibliothèques Homebrew utilisées sont construites pour macOS 27.0 ou 27.2. Ce bundle local est qualifié sur l'hôte de test. L'avertissement de disponibilité libc++ du SDK et les avertissements existants de compilation concernent principalement les `override` manquants, les champs ou paramètres inutilisés et les initialisations partielles. Les journaux qmake et make sont dans le répertoire de build.

Le premier lancement en sandbox a été arrêté par la création du dossier de configuration par défaut. Après redirection via `XDG_CONFIG_HOME`, la sandbox a aussi bloqué des services macOS de fenêtres et de presse-papiers. Le lancement natif suivant, hors de ces restrictions, est resté actif pendant six secondes avant arrêt par le harnais de vérification. La détection et la connexion automatique étaient désactivées.

```sh
cd /private/tmp/openrgb-phase2/reference
mkdir -p config-smoke xdg-smoke
export XDG_CONFIG_HOME="$PWD/xdg-smoke"
./OpenRGB.app/Contents/MacOS/OpenRGB --version
./OpenRGB.app/Contents/MacOS/OpenRGB --gui --nodetect --noautoconnect --config "$PWD/config-smoke"
```

Commandes de compilation du binaire corrigé.

```sh
mkdir -p /private/tmp/openrgb-phase2/final
cd /private/tmp/openrgb-phase2/final
export PATH="/opt/homebrew/opt/qt@5/bin:/opt/homebrew/bin:$PATH"
qmake /Users/thomasbeuraert/Documents/OpenRGB/OpenRGB.pro > qmake.log 2>&1
make -j12 > build.log 2>&1
```

La compilation propre finale de `1860c160` reprend la même commande qmake et `make -j12` dans `/private/tmp/openrgb-phase2/release-check`. Elle a produit `OpenRGB 1.1+ (git191)` en Mach-O arm64, avec les mêmes avertissements de cible macOS au lien. L'entrée du runner est absente du binaire de production. `--version` et la commande CLI suivante ont retourné 0. Le lancement natif de l'interface est resté actif pendant six secondes avant arrêt par le harnais de vérification.

```sh
cd /private/tmp/openrgb-phase2/release-check
mkdir -p config-smoke xdg-smoke
export XDG_CONFIG_HOME="$PWD/xdg-smoke"
./OpenRGB.app/Contents/MacOS/OpenRGB --list-devices --nodetect --noautoconnect --config "$PWD/config-smoke"
./OpenRGB.app/Contents/MacOS/OpenRGB --gui --nodetect --noautoconnect --config "$PWD/config-smoke"
```

L'intégration a révélé deux pilotes AIO qui utilisaient encore l'ancien constructeur Aura. Après conversion au chemin commun, la compilation complète a réussi. Le premier essai hors écran a exposé un accès hors limites sur un contrôleur sans mode. Un essai complémentaire a mis en évidence le délai de rafraîchissement du bouton lors du passage en Off. Les deux scénarios passent après correction.

## Banc de régression

```sh
mkdir -p /private/tmp/openrgb-phase2/test-compile
cd /private/tmp/openrgb-phase2/test-compile
export PATH="/opt/homebrew/opt/qt@5/bin:/opt/homebrew/bin:$PATH"
qmake /Users/thomasbeuraert/Documents/OpenRGB/OpenRGB.pro CONFIG+=phase2_regression > qmake.log 2>&1
make -j10 > regression-final-build.log 2>&1
./OpenRGBPhase2Tests.app/Contents/MacOS/OpenRGBPhase2Tests -platform offscreen > regression-run.log 2>&1
```

Le runner a réussi trois exécutions consécutives. Les avertissements Qt sur `propagateSizeHints()` proviennent du plugin hors écran. Les avertissements HID et les rejets de tailles dans ce journal sont les erreurs injectées et les validations attendues.

| Cas | Vérification réalisée |
| --- | --- |
| D1/D2 | Filtre VID/PID/page/usage, échec d'ouverture, écritures courtes, erreurs de lecture, timeout, réponse trop courte ou d'identifiant inattendu, topologie invalide et échec du passage initial en Direct. Firmware complet et firmware absent. Une fermeture par ouverture réussie. Réessai valide, mappage rapporté et repli AULA3. Les chemins Terminal, Addressable, cartes mères, Strix LC III, Ryuo et anciens Strix LC sont exercés. |
| Q1/Q2 | Sélection d'une zone fixe, d'un segment et de zones ARGB vides. Transitions Direct, Static, Off, retour Direct, ouverture et annulation, acceptation d'un redimensionnement avec conservation de la sélection, chargement d'un profil en Static. Vérification du bouton « Edit Device » sur un contrôleur configurable. |
| Q3 | Invalidation d'un éditeur lors d'une modification externe de géométrie, destruction de la page avec éditeur ouvert et réouverture après recréation de la page et du contrôleur. |
| C1/C2 | Trois zones indépendantes, conservation des couleurs voisines, zéro explicite, indices invalides, taille négative, totaux 499/500/501, sauvegarde et restauration via `Configuration.json`, redistribution du budget par diminution puis augmentation et rejet d'une configuration simulée au-delà du plafond. |
| R1 | Contrôle en mémoire de la destination, des couleurs et des rapports Direct à 0, 1, 20, 21, 255, 256, 257, 261 et 500 LED. |
| X1 | Initialisation des adaptateurs Aura plus anciens, autre carte Aura hors plafond partagé, page sans mode, changement de contrôleur et aller-retour de la topologie dans les formats de description SDK 5 et 6. |

La simulation remplace l'entrée normale du processus et les appels HID utilisés par les cas de test. L'édition standard du programme est compilée sans la source du fixture. La sérialisation SDK est vérifiée en mémoire. Les transferts sur un client réseau réel et les anciens fichiers binaires `.orp` ne font pas partie des essais exécutés.

## Préparation de la validation Windows

Les résultats macOS et du banc simulé sont des vérifications logicielles. Restent à exécuter le build MSVC x64 et H1/H2 sur la B660-F Windows 11, avec le firmware en place, ainsi qu'un build Linux et des essais avec des contrôleurs physiques représentatifs. La campagne doit relever le mappage physique, la version du firmware, la réponse aux changements de mode, la réouverture des profils et le comportement après veille ou redétection. L'identification DMI exacte et l'application du plafond logiciel sont à confirmer sur l'exemplaire Windows. [Procédure Windows](WINDOWS_VALIDATION.md).

Le moteur d'effets indépendants est prévu pour la phase 3. Son point d'intégration proposé est le mode Direct des périphériques qui l'exposent, après validation du propriétaire et qualification du matériel. [Feuille de route](ROADMAP.md).
