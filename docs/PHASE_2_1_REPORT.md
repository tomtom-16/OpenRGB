# Rapport de phase 2.1 — Vue graphique des LED

Branche `feature/b660f-enhanced`, base `1510813e`. Le symptôme a été reproduit en simulation sur macOS. Les essais sur la carte ASUS ROG STRIX B660-F GAMING WIFI et la compilation Windows restent à réaliser après validation du transfert. La compilation multiplateforme et GitHub Actions sont suspendues. [Feuille de route](ROADMAP.md), [procédure Windows](WINDOWS_VALIDATION.md).

## Causes établies et corrections

| Constat | Vérification et correction |
| --- | --- |
| Règles de visibilité divergentes | Le clic acceptait tout mode déclarant une capacité par LED, alors que le chemin de mise à jour des modes examinait en partie le type de couleur courant et ignorait le compteur total de LED. Sur la base, le cadre restait ouvert après le passage à zéro. Le prédicat commun exige désormais un mode par LED effectif et un périphérique peuplé. Le bouton a un état coché lié à la page active. Un contrôleur générique vérifie le passage entre les deux types de couleur d’un même mode. L1, L2, L3. |
| Demande périmée après réouverture et reprise pendant le scan | Le banc a reproduit la réouverture d’une page avec son ancien état et l’affichage d’une page recréée avant la fin de la redétection. La demande globale est réappliquée à la liste courante et suspendue pendant le scan. L4. |
| Onglet de plugin au milieu des pages à retirer | L’ancien parcours relisait le même onglet et laissait une page obsolète derrière le plugin. Le banc a confirmé la survie de l’ancienne page. La boucle retire chaque page devenue obsolète. La mise à jour du bouton et du cadre filtre les onglets de périphériques. La destruction de la fenêtre retire aussi son rappel de réglages, dont l’ancien comportement produisait des appels Qt sur des objets déjà détruits lors des essais de réouverture. L4, L5. |
| Segment matriciel et cache de dessin | Un segment de la dernière zone lisait `segment_pos[zone_idx]`, qui pouvait dépasser le tableau. La régression échouait sur la position horizontale du pixel témoin. Le dessin utilise l’index de segment et repart de positions vierges, même à nombre de LED constant. Les cartes sont lues à partir de copies de zones, les indices sont bornés et le redessin est demandé à Qt. Les couleurs RGB sont relues par valeur. L2, L6. |

La demande d’affichage appartient à la session. Si la page sélectionnée est en mode matériel ou si tout le périphérique est vide, le bouton est indisponible et décoché. Revenir à un mode par LED ou repeupler le périphérique rétablit une demande active. Une zone sélectionnée vide peut coexister avec l’affichage des LED des autres zones. `show_led_view` reste le réglage de démarrage. L5 relit le fichier de réglages et recrée la fenêtre dans le même processus.

Les logs `[LED View]` sont émis au niveau debug lors d’un changement de demande, d’éligibilité ou de visibilité et lors d’une reconstruction. Ils indiquent le périphérique, les index de zone et de segment, le nombre de LED, la demande effective de la page, l’ouverture du cadre dans la page, la raison d’une indisponibilité, et le nombre de positions calculées. Le dessin repose sur un canevas par page et des rectangles peints. [Audit détaillé](BUG_ANALYSIS.md#phase-21--toggle-led-view), [plan de test](TEST_PLAN.md#phase-21--vue-graphique-des-led).

## Fichiers et commits

| Commit | Fichiers et portée |
| --- | --- |
| `e1c1f936` | `qt/OpenRGBDialog/OpenRGBDialog.{cpp,h,ui}` et `qt/OpenRGBDevicePage/OpenRGBDevicePage.{cpp,h}`. État de la vue, réglage, changements de mode et cycle de vie des onglets. |
| `2552db49` | `qt/DeviceView.{cpp,h}` et `qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp`. Reconstruction, bornes du dessin et rafraîchissement du canevas. |
| Banc et documentation | `tests/Phase2Regression.cpp`, `docs/BUG_ANALYSIS.md`, `docs/TEST_PLAN.md`, `docs/WINDOWS_VALIDATION.md`, `docs/ROADMAP.md` et ce rapport. |

## Validation exécutée

macOS 27.3 `26C62`, Apple Silicon, qmake 3.1 et Qt Widgets 5.15.19. Construction qmake de production dans un répertoire neuf et recompilation des dernières modifications dans ce même répertoire. `file` identifie un exécutable Mach-O arm64. La version `1.1+ (git192)` et le hash affiché sont issus du qmake initial lancé sur la base de travail, avant les commits de correction. La compilation et le lien final incluent le code corrigé. Les avertissements de lien concernant les versions minimales de macOS des bibliothèques Homebrew correspondent à ceux de phase 2. [Kit et commandes de phase 2](PHASE_2_REPORT.md#kit-et-compilation-macos).

| Vérification | Résultat |
| --- | --- |
| Reproduction sur la base | D1/D2, C1/C2/R1 et Q1/Q2/Q3/X1 passent. Les nouveaux contrôles échouent notamment à zéro LED, à la réouverture d’un onglet et lors de la recréation de la liste avant la fin du scan. |
| Régressions isolées pendant la correction | L4 échoue avant la correction du retrait autour d’un onglet de plugin. L6 échoue avant la correction de l’index du segment matriciel. |
| Banc complet Qt hors écran | Trois exécutions réussies. D1/D2, C1/C2/R1, Q1/Q2/Q3/X1 et L1 à L6. L1 à L6 vérifient des widgets Qt réels et des pixels rendus. |
| Banc complet Cocoa | Une exécution réussie du même binaire avec le backend natif. |
| Binaire de production | `--version` et `--list-devices --nodetect --noautoconnect` réussissent. La fenêtre Cocoa lancée avec la même configuration isolée reste active six secondes, puis le harnais l’arrête. |

Le banc reproduit la redétection en publiant les notifications de démarrage, de changement de liste et de fin avec des contrôleurs simulés. Les délais d’une redétection USB réelle, la veille, les profils d’autres exemplaires et la concurrence d’un client SDK ou d’un producteur externe sous charge restent à vérifier. Les limites de la première campagne demeurent pour les anciens fichiers binaires `.orp`, Qt 6, Windows et Linux. La campagne Windows doit établir si les défauts reproduits expliquent l’incident d’origine et vérifier les transitions sur la carte réelle. [Scénarios Windows](WINDOWS_VALIDATION.md#affichage-des-led--phase-21).
