# OpenRGB — Audit transversal de robustesse, phase 2.2

**Base** · Branche `feature/b660f-enhanced`, commit `645f3d26403d18435b07db5440007640a850b438`.

**Cible** · ASUS ROG STRIX B660-F GAMING WIFI sous Windows 11 x64, sans Armoury Crate ni plugin OpenRGB Effects.

**Résultat** · 34 anomalies, dont 3 confirmées en simulation et 13 de gravité P1. Aucune anomalie P0 n’a été classée dans les chemins examinés.

## Périmètre réalisé

- Interface Qt, fenêtre principale, pages de périphériques, vue LED, éditeurs de zone, de périphérique et de matrice, profils, pages client et serveur, et recherche ciblée de motifs dans les réglages, plugins et console. [Interface](UI_AUDIT.md).
- Zones, segments, cartes, buffers et modes, de la modification Qt à l’adaptateur Aura USB, au profil et au SDK. Vérification du chemin générique et comparaison ciblée avec MSI. [Zones et modes](ZONES_AND_MODES_AUDIT.md).
- Persistance JSON, réglages, restauration de topologie, inventaire de la migration historique et délégation au client local. [Profils](PROFILES_AUDIT.md).
- Détection et retrait, possession des handles, transport Aura USB et motifs voisins dans une sélection de contrôleurs. [Contrôleurs](CONTROLLERS_AUDIT.md).
- Partage des données et durées de vie, files de mise à jour, recompositions Qt, notifications et interactions avec plugins et SDK. [Multithreading](THREADING_AUDIT.md), [performance](PERFORMANCE_AUDIT.md), [plugins et SDK](PLUGINS_AND_SDK_AUDIT.md).

Les chemins spécialisés des autres protocoles matériels, les dépendances embarquées, les traductions, le parcours clavier de l’ensemble des dialogues, les plugins tiers et la couverture exhaustive du CLI restent hors audit détaillé. Les branches Windows et Linux ont été examinées lorsqu’elles intersectaient les constats. Aucun build ni test n’a été exécuté sur ces plateformes. Il n’y a eu ni session réseau réelle ni communication avec un périphérique physique.

## Outils et résultats

| Vérification | Résultat effectif |
| --- | --- |
| Lecture du code et historique Git | Recherches avec rg, lecture des définitions et appelants, et comparaison avec les corrections de phase 2 et 2.1, en particulier `6291eae1`, `c445ecd8`, `e1c1f936` et `2552db49`. |
| Banc existant sur macOS ARM64 | qmake 3.1, Qt 5.15.19, Apple Clang 21.0.0. Build qmake avec `CONFIG+=phase2_regression` dans un dossier temporaire et exécution hors écran avec code 0. Tous les groupes affichent PASS, soit D1/D2, C1/C2/R1, Q1/Q2/Q3/X1, L1–L5, la variante L3 et L6. X1 désigne ici les sous-cas du runner macOS, dont les descriptions SDK v5/v6, et la qualification multiplateforme reste à faire. |
| Clang Static Analyzer | Cinq unités analysées avec `clang++ --analyze` et les en-têtes et options qmake du build. Réussite de l’analyse de RGBController, ProfileManager, OpenRGBZoneEditorDialog, OpenRGBServerInfoPage et RGBController_AsusAuraUSB. Un diagnostic `deadcode.DeadStores` à la ligne 2810 de RGBController.cpp concerne une variable locale inutilisée dans le calcul de taille. Il a été écarté du registre comme avertissement sans conséquence fonctionnelle démontrée. [Source](../../RGBController/RGBController.cpp#L2810) |
| ASan et UBSan | Instrumentation partielle conjointe de RGBController, ProfileManager, OpenRGBZoneEditorDialog et du point d’entrée de test. Lien avec les autres objets du build ordinaire et les bibliothèques installées. Le banc existant a de nouveau réussi hors écran. Aucun diagnostic ASan/UBSan dans les exécutions valides. La détection des fuites était désactivée. Ce passage ne couvre ni l’intégralité du binaire ni les races de données. |
| Vérifications ciblées | Un harnais temporaire, hors dépôt, a réutilisé la simulation Aura du banc. Il a confirmé le marquage d’une liste de segments vide, la désactivation d’Annuler et le succès annoncé lors d’une écriture de profil vers une destination occupée par un répertoire. La première tentative sur le flag de segment a omis la connexion d’acceptation normalement installée par la page Qt. Le harnais a été corrigé pour reproduire cette connexion et la relance a réussi. [UI-001](BUG_REGISTER.md#ui-001), [UI-002](BUG_REGISTER.md#ui-002), [PROFILE-001](BUG_REGISTER.md#profile-001) |
| Autres outils | clang-tidy et scan-build étaient absents du PATH. Aucun outil n’a été installé. Les avertissements de plateforme libc++, de lien Homebrew et d’affichage hors écran ont été conservés dans les sorties. |

Les commandes et journaux de cette session sont dissociés du dépôt dans `/private/tmp/openrgb-audit-2.2.rriXds`. Les vérifications exécutées ne remplacent pas les futurs tests de stress, d’interopérabilité réseau, de migration sur fichiers historiques ou de qualification Windows. Aucune mesure de performance n’a été effectuée. [Banc existant](../../tests/Phase2Regression.cpp#L881), [plan de test](../TEST_PLAN.md).

## Gravité et niveau de preuve

| Gravité | Confirmé | Démontré | Probable | Hypothétique | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| P0 | 0 | 0 | 0 | 0 | 0 |
| P1 | 1 | 10 | 2 | 0 | 13 |
| P2 | 2 | 15 | 0 | 0 | 17 |
| P3 | 0 | 3 | 0 | 1 | 4 |
| **Total** | **3** | **28** | **2** | **1** | **34** |

Les trois confirmations portent sur le scénario précis reproduit. Pour PROFILE-001, le faux succès du profil JSON a été exécuté. Les autres chemins d’écriture et la troncature sont établis par lecture du code. [Registre indexé](BUG_REGISTER.md).

## Constats prioritaires

- **Intégrité des profils.** PROFILE-001 confirme un faux succès lors d’un échec d’enregistrement. PROFILE-004 peut écarter une source historique après une conversion non vérifiée. MODE-001 permet de réutiliser un index actif incompatible. [PROFILE-001](BUG_REGISTER.md#profile-001), [PROFILE-004](BUG_REGISTER.md#profile-004), [MODE-001](BUG_REGISTER.md#mode-001).
- **B660-F.** Les en-têtes configurables sont concernés par UI-001 et UI-002 en simulation et potentiellement par UI-003 lors d’une édition par groupes. PROFILE-001 affecte la persistance de la configuration. Les changements de mode après une erreur transport et les chevauchements entre profil, rescan et trames restent prioritaires. [UI-001](BUG_REGISTER.md#ui-001), [UI-002](BUG_REGISTER.md#ui-002), [UI-003](BUG_REGISTER.md#ui-003), [MODE-003](BUG_REGISTER.md#mode-003), [THREAD-001](BUG_REGISTER.md#thread-001), [THREAD-002](BUG_REGISTER.md#thread-002).
- **Moteur d’effets.** La propriété des plages, l’ordre mode puis couleurs, l’atomicité d’un chargement et l’arrêt avant retrait doivent être définis avant l’intégration. Les chemins SDK v6 ajoutent une contrainte d’ordre entre une topologie et ses couleurs. [ZONE-002](BUG_REGISTER.md#zone-002), [THREAD-004](BUG_REGISTER.md#thread-004), [THREAD-005](BUG_REGISTER.md#thread-005), [SDK-002](BUG_REGISTER.md#sdk-002), [SDK-004](BUG_REGISTER.md#sdk-004).

## Priorités de décision

**Avant le transfert Windows.** Faire valider d’abord PROFILE-001, MODE-001 et THREAD-003. Pour une campagne incluant profil et rescan concurrents, ajouter THREAD-001 et THREAD-002 à la validation préalable. Réutiliser C1/C2, L3/L4 et R3. Décider séparément d’UI-001 et UI-002, dont les corrections proposées sont locales.

**Après qualification Windows.** Reprendre MODE-003 après simulation d’un échec de transport en session et collecte des transitions H2 normales. Reporter la qualification hors cible des autres adaptateurs Aura et MSI à la campagne correspondante. Les anomalies de protocole et de durée de vie du SDK deviennent prioritaires si le transfert inclut un client actif.

**Sans intervention immédiate.** Les performance P3 peuvent attendre les mesures R3. L’inventaire HID et la reconstruction des mappers sont des travaux ciblés à programmer selon l’usage. [Ordre et cas de test proposés](FIX_RECOMMENDATIONS.md).

## Vérification finale

À la clôture de l’audit, avant le commit documentaire autorisé ensuite par le propriétaire, HEAD pointait toujours sur `645f3d26403d18435b07db5440007640a850b438`. L’index et le diff des fichiers suivis étaient vides. Les seuls ajouts étaient les dix Markdown de ce dossier. Aucune correction ni publication n’a été effectuée.
