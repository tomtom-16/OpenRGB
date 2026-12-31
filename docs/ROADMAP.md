# Feuille de route du fork

La phase 1 s'arrête aux documents d'audit. Les étapes ci-dessous sont soumises à validation explicite.

| Étape | Travail proposé et résultat attendu |
| --- | --- |
| 0. Choisir la base | Recommandation soumise à validation. Utiliser HEAD, issu de 1.1, pour conserver les correctifs Aura déjà présents. Si le tag 1.1 strict est demandé, reproduire d'abord les cas sur les deux bases et examiner un portage ciblé des correctifs nécessaires. [Comparaison](ARCHITECTURE.md#instantané-audité). |
| 1. Isoler les reproductions | Préparer un contrôleur de test sans USB, consigner le kit macOS/Windows/Linux et relever la signature HID de la B660-F Windows. Fixer un état de référence pour le clic, le rescan, les profils et les sorties Direct. [Plan de test](TEST_PLAN.md). |
| 2. Sécuriser l'initialisation | Donner une propriété unique au handle HID dès l'ouverture. Traiter séparément échec d'écriture, timeout, réponse courte et table incohérente. Publier le contrôleur après validation. Conserver les chemins de repli existants lorsqu'ils sont valides et journaliser le chemin utilisé. [Détecteur](../Controllers/AsusAuraUSBController/AsusAuraUSBController/AsusAuraUSBControllerDetect.cpp#L89), [lectures](../Controllers/AsusAuraUSBController/AsusAuraUSBController/AsusAuraUSBController.cpp#L87). |
| 3. Fiabiliser édition et taille | Partager un prédicat d'édition fondé sur la sélection valide et les capacités entre l'état Qt et le clic. Permettre l'édition de la géométrie d'une zone ARGB vide ou en mode matériel. Rattacher le dialogue à la page, gérer l'invalidation du contrôleur et restaurer la sélection par identité. Valider index, bornes et total B660-F au point de mutation commun, y compris import et restauration, avec résultat exploitable par l'interface. Préserver la distinction zéro configuré / taille inconnue. [Page](../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L2321), [mutation](../RGBController/RGBController.cpp#L2222), [persistance](../ProfileManager.cpp#L1391). |
| 4. Effets intégrés | Ajouter un moteur logiciel intégré utilisant Direct et une interface de réglage par zone. Activer d'abord sur la B660-F dont le mappage physique est vérifié. Éprouver les conflits avec les autres producteurs et l'arrêt lors des changements de topologie. [Chemin Direct existant](../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp#L311). |
| 5. Qualification | Exécuter le plan de test sur les trois systèmes, sur la B660-F Windows et avec des périphériques représentatifs. Valider l'installation Windows x64, les configurations existantes et la redistribution sous GPLv2. [Plan de test](TEST_PLAN.md), [licence](../LICENSE#L1). |

## Schéma proposé pour les effets logiciels

- Conserver un état par contrôleur et connecteur, avec une identité vérifiée au rattachement. Pour la B660-F, vérifier la correspondance entre le connecteur sérigraphié, l'entrée de topologie et le canal Direct. L'identité doit survivre au renommage des zones et distinguer un contrôleur recréé au rescan.
- Produire les couleurs par zone à partir d'une horloge monotone. Pour une première version, utiliser trois effets simples et testables, par exemple couleur fixe, respiration et dégradé mobile, avec paramètres et activation par connecteur. Une zone à zéro LED ne génère pas de trame.
- Regrouper les pixels avant remise au contrôleur. Vérifier la révision de la topologie et les longueurs au moment d'appliquer la trame. Sérialiser la remise et l'écriture par périphérique avec les mutations existantes, en s'appuyant sur les chemins Direct vérifiés. Évaluer une mise à jour complète coalescée puis l'intérêt d'écritures ciblées. Préserver en mémoire les pixels des zones sans effet lors d'un envoi complet. Borner la cadence selon le temps de transfert mesuré et remplacer les trames devenues obsolètes. [File de mise à jour](../RGBController/RGBController.cpp#L2022), [accès ciblé](../RGBController/RGBController.cpp#L2049), [sortie Aura](../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp#L311).
- Pour la première version, le périphérique entre en Direct pendant une session d'effets logiciels. Définir une règle d'arbitrage unique pour les commandes GUI, profil, CLI/SDK, le changement de mode et la fermeture. Arrêter ou suspendre le rendu avant de laisser un autre producteur prendre la main, avec un état visible à l'écran. Pour une prise en charge future des modes matériels mixtes, exiger une mesure séparée de l'isolation des canaux et de leurs transitions.
- Sauvegarder les paramètres d'effet dans des données versionnées et facultatives. Charger les profils anciens sans activer d'effet implicitement. Conserver la géométrie dans son chemin existant et tester le raccordement des effets après rescan et restauration. [Configuration](../ProfileManager.cpp#L926), [chargement](../ProfileManager.cpp#L464).
- Pour limiter la portée, garder les capacités génériques de modes par zone au service des contrôleurs qui les déclarent déjà. Le nouveau moteur utilise les trames Direct et sa propre configuration d'effet. Les extensions du SDK ou des modes matériels par zone peuvent être évaluées séparément. [Modes génériques](../RGBController/RGBController.cpp#L1105), [interface Qt existante](../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L1396).

## Limites de livraison

Appliquer la limite de 500 LED cumulées sur les trois connecteurs de la B660-F au flux de configuration de ce modèle, avec validation des anciennes configurations et message exploitable en cas de dépassement. Préserver les limites individuelles déjà déclarées par les autres périphériques. La consommation réelle dépend des rubans et de leur alimentation. [Manuel ASUS, p. 1-14](https://dlcdnets.asus.com/pub/ASUS/mb/LGA1700/ROG%20STRIX%20B660-F%20GAMING%20WIFI/E19230_ROG_STRIX_B660-F_GAMING_WIFI_UM_WEB.pdf#page=28).

La première livraison doit fonctionner avec les commandes déjà implémentées dans le dépôt et se valider avec le firmware en place. Documenter les performances mesurées avant d'arrêter une cadence par défaut.

## Point d'arrêt de la phase 2

Les correctifs d'initialisation, d'édition et de taille ainsi que le banc sans matériel sont documentés dans le [rapport de phase 2](PHASE_2_REPORT.md). La [qualification Windows](WINDOWS_VALIDATION.md) reste à exécuter. La phase 3 est soumise à une nouvelle validation du propriétaire. La conception du moteur d'effets pourra s'appuyer sur l'interface Direct déjà utilisée par les contrôleurs compatibles, avec qualification matérielle par périphérique.

## Phase 2.1 — Affichage des LED

La compilation multiplateforme et GitHub Actions sont suspendues. Le développement se poursuit sur macOS avec le banc simulé. Le transfert vers le PC Windows 11 attend la validation du propriétaire. La prochaine qualification prévoit la compilation native Windows et la campagne matérielle sur la B660-F. [Rapport de phase 2.1](PHASE_2_1_REPORT.md), [procédure Windows](WINDOWS_VALIDATION.md).

## Phase 2.3 — Corrections de robustesse

L’audit 2.2 reste disponible dans son commit documentaire. PROFILE-001, PROFILE-004, MODE-001, UI-001, UI-002 et THREAD-003 font partie de la phase 2.3. Le travail sur THREAD-001 et THREAD-002 requiert la validation d’une transaction d’état par contrôleur et d’un modèle de durée de vie des opérations de profil. Le transfert vers Windows 11 et les essais physiques restent soumis à l’accord du propriétaire du fork. [Rapport 2.3](PHASE_2_3_REPORT.md), [plan de test](TEST_PLAN.md#phase-23--robustesse).
