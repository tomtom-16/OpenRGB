# Registre des anomalies — phase 2.2

Référence `645f3d26403d18435b07db5440007640a850b438`. Les fiches décrivent les chemins examinés et s’adressent à la validation individuelle avant correction. Les liens source utilisent les lignes de cet instantané. Le champ B660-F indique la portée déduite du code sauf mention explicite de la simulation. Les cas de test proposés prolongent le [plan existant](../TEST_PLAN.md).

**Gravité** · P0 critique, P1 important, P2 modéré, P3 mineur.

**Preuve** · Confirmé par exécution, Démontré par chemin de code, Probable avec validation manquante, Hypothétique à investiguer. La preuve porte sur le défaut décrit et les effets matériels restent à qualifier.

| ID | Gravité | Preuve | Titre |
| --- | --- | --- | --- |
| [UI-001](#ui-001) | P2 | Confirmé | Le bouton Remove Segment modifie une liste vide |
| [UI-002](#ui-002) | P2 | Confirmé | Un segment invalide désactive aussi Annuler |
| [UI-003](#ui-003) | P2 | Démontré | La taille d’un segment groupé diverge de son curseur |
| [UI-004](#ui-004) | P2 | Démontré | Save To Device applique deux prédicats différents |
| [UI-005](#ui-005) | P2 | Démontré | Les champs de couleur restent obsolètes après une commande externe |
| [UI-006](#ui-006) | P2 | Démontré | Le bouton Connect accepte une valeur de port sans validation |
| [ZONE-001](#zone-001) | P1 | Démontré | La limite générique de taille dépend du plafond partagé |
| [ZONE-002](#zone-002) | P1 | Démontré | Le compte physique sert à borner un tampon logique réduit |
| [ZONE-003](#zone-003) | P2 | Démontré | Les couleurs suivent les offsets globaux lors d’un redimensionnement générique |
| [ZONE-004](#zone-004) | P2 | Démontré | La taille d’une carte matricielle JSON est déduite avant de valider sa table |
| [MODE-001](#mode-001) | P1 | Démontré | Le chargement de profil traite le mode global actif comme un index portable |
| [MODE-002](#mode-002) | P2 | Démontré | Un mode global exclusif laisse des modes de zone actifs via SDK |
| [MODE-003](#mode-003) | P1 | Probable | Le cache Aura accepte une transition dont le transport a échoué |
| [PROFILE-001](#profile-001) | P1 | Confirmé | Une sauvegarde peut tronquer le fichier et annoncer un succès |
| [PROFILE-002](#profile-002) | P2 | Démontré | Le nom actif peut masquer un chargement partiel |
| [PROFILE-003](#profile-003) | P2 | Démontré | Un profil illisible laisse le choix Qt sans explication immédiate |
| [PROFILE-004](#profile-004) | P2 | Démontré | La migration archive l’ancien format sans vérifier la sauvegarde |
| [PROFILE-005](#profile-005) | P2 | Démontré | La lecture JSON vérifie la syntaxe mais applique l’état avant validation de sa structure |
| [HID-001](#hid-001) | P1 | Démontré | Des adaptateurs Aura périphériques interprètent des lectures HID non vérifiées |
| [HID-002](#hid-002) | P1 | Démontré | Trois gestionnaires se détruisent dans leur constructeur |
| [HID-003](#hid-003) | P3 | Démontré | L’inventaire HID perd le pointeur de tête de son énumération |
| [THREAD-001](#thread-001) | P1 | Démontré | Le profil écrit dans les buffers lus par le travailleur du contrôleur |
| [THREAD-002](#thread-002) | P1 | Démontré | Le profil copie une liste de pointeurs sans protection de durée de vie |
| [THREAD-003](#thread-003) | P1 | Démontré | Des callbacks Qt survivent à leur destinataire |
| [THREAD-004](#thread-004) | P2 | Démontré | Un callback de contrôleur peut bloquer son propre retrait |
| [THREAD-005](#thread-005) | P2 | Démontré | Le travailleur peut effacer une mise à jour déposée pendant l’envoi |
| [PERF-001](#perf-001) | P3 | Démontré | SetCustomMode publie deux mises à jour pour une seule sélection |
| [PERF-002](#perf-002) | P3 | Démontré | Select All LEDs rafraîchit plusieurs fois la même sélection |
| [PERF-003](#perf-003) | P3 | Hypothétique | Le coût de mise à jour de la vue LED peut croître sous rendu continu |
| [PERF-004](#perf-004) | P2 | Démontré | La page SDK cliente conserve trois QSignalMapper par actualisation |
| [SDK-001](#sdk-001) | P1 | Démontré | Une description réseau rejetée peut modifier le miroir actif |
| [SDK-002](#sdk-002) | P1 | Démontré | Le miroir réseau publie ses couleurs en dehors du verrou de lecture |
| [SDK-003](#sdk-003) | P1 | Probable | Le déchargement d’un plugin peut chevaucher un appel SDK |
| [SDK-004](#sdk-004) | P2 | Démontré | La coalescence peut faire passer des couleurs devant leur nouvelle topologie |

## UI-001

**Le bouton Remove Segment modifie une liste vide**

- **Description et comportement observé ou déduit.** Le clic ne retire aucun élément mais marque la configuration comme modifiée. Si la boîte est validée, le flag peut être sauvegardé.
- **Fonctions concernées.** `OpenRGBZoneEditorDialog::OpenRGBZoneEditorDialog` et `on_RemoveSegmentButton_clicked`.
- **Chemin d’exécution et déclenchement.** Une zone éditable pour les segments est vide. Le bouton reste actif, le clic positionne le flag de configuration puis demande le retrait de l’index -1.
- **Attendu.** Désactiver le bouton à zéro élément et conserver l’état d’origine.
- **Observation en simulation.** La simulation a constaté le bouton actif à vide et le flag après application sur un contrôleur Aura simulé.
- **Conséquences utilisateur.** État personnalisé persistant créé par une action sans effet visible.
- **Périphériques concernés.** Zones qui autorisent l’édition de segments.
- **B660-F.** Applicable aux en-têtes ARGB qui exposent cette capacité.
- **Moteur d’effets.** Une distinction entre segments par défaut et segments personnalisés peut être faussée.
- **Gravité.** P2.
- **Niveau de preuve.** Confirmé.
- **Reproduction ou vérification.** Sur une zone simulée sans segment, relever l’état du bouton et du flag avant et après clic et validation.
- **Correction proposée.** Calculer l’éligibilité à partir du nombre d’éléments et ne marquer la zone qu’après retrait effectif.
- **Complexité.** Faible.
- **Risque de régression.** Faible. Couvrir les groupes et la réinitialisation.
- **Tests nécessaires.** Q2, C1, L2. Vérifier zéro, une ligne et groupe vide. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [OpenRGBZoneEditorDialog.cpp L163](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L163), [OpenRGBZoneEditorDialog.cpp L367](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L367), [OpenRGBZoneEditorDialog.cpp L392](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L392), [OpenRGBZoneEditorDialog.cpp L440](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L440), [OpenRGBZoneEditorDialog.cpp L676](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L676), [OpenRGBZoneEditorDialog.ui L24](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.ui#L24), [OpenRGBDevicePage.cpp L2341](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L2341).

## UI-002

**Un segment invalide désactive aussi Annuler**

- **Description et comportement observé ou déduit.** Les deux boutons héritent de l’état désactivé du conteneur.
- **Fonctions concernées.** `OpenRGBZoneEditorDialog::CheckSegmentsValidity`.
- **Chemin d’exécution et déclenchement.** Une zone de taille positive reçoit un segment de longueur initiale zéro. La validation désactive tout le ButtonBox qui contient OK et Annuler.
- **Attendu.** Conserver Annuler accessible pendant toute édition.
- **Observation en simulation.** Le contrôle hors écran a constaté que les deux boutons étaient désactivés.
- **Conséquences utilisateur.** L’utilisateur perd son bouton d’abandon pendant une saisie courante.
- **Périphériques concernés.** Tous les éditeurs de zone avec segments modifiables.
- **B660-F.** Applicable aux en-têtes ARGB configurables.
- **Moteur d’effets.** Un futur éditeur d’effets partagé avec ce dialogue hériterait de cette interaction.
- **Gravité.** P2.
- **Niveau de preuve.** Confirmé.
- **Reproduction ou vérification.** Ajouter un segment de taille zéro dans une zone simulée de taille positive. Inspecter OK et Annuler.
- **Correction proposée.** Appliquer la validation à OK et afficher la cause près des champs.
- **Complexité.** Faible.
- **Risque de régression.** Faible. Vérifier les raccourcis et les boutons de réinitialisation.
- **Tests nécessaires.** Q2, Q3, C1. Annuler pendant une édition invalide sans persistance. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [OpenRGBZoneEditorDialog.cpp L595](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L595), [OpenRGBZoneEditorDialog.cpp L617](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L617), [OpenRGBZoneEditorDialog.cpp L645](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L645), [OpenRGBZoneEditorDialog.cpp L668](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L668), [OpenRGBZoneEditorDialog.ui L114](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.ui#L114).

## UI-003

**La taille d’un segment groupé diverge de son curseur**

- **Description et comportement observé ou déduit.** Un enfant conserve un curseur obsolète. Le mouvement d’un autre curseur peut écraser la taille saisie.
- **Fonctions concernées.** `OpenRGBZoneEditorDialog::OnSegmentTextChanged` et `OnSegmentSliderChanged`.
- **Chemin d’exécution et déclenchement.** Le texte d’un enfant de groupe est édité. La synchronisation texte vers curseur parcourt uniquement les lignes de premier niveau. Ensuite un changement de curseur parcourt aussi les enfants et recopie leurs anciennes valeurs.
- **Attendu.** Synchroniser le curseur et le texte de la seule ligne modifiée.
- **Conséquences utilisateur.** Dimensions et offsets différents de la saisie lors de la validation.
- **Périphériques concernés.** Zones segmentables utilisant des groupes.
- **B660-F.** Applicable si des groupes sont utilisés sur les en-têtes ARGB.
- **Moteur d’effets.** Les plages attribuées aux effets peuvent changer involontairement.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Créer deux segments enfants simulés. Saisir une longueur dans le premier, puis déplacer le curseur du second et comparer la valeur du premier.
- **Correction proposée.** Lier les deux champs au niveau de la ligne, bloquer localement le signal de retour et dériver les limites de la taille en cours.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Import, réinitialisation et groupes utilisent le même formulaire.
- **Tests nécessaires.** Q2, C1, L6. Vérifier groupes et segments simples après import et sauvegarde. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [OpenRGBZoneEditorDialog.cpp L255](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L255), [OpenRGBZoneEditorDialog.cpp L306](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L306), [OpenRGBZoneEditorDialog.cpp L410](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L410), [OpenRGBZoneEditorDialog.cpp L519](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L519), [OpenRGBZoneEditorDialog.cpp L534](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L534).

## UI-004

**Save To Device applique deux prédicats différents**

- **Description et comportement observé ou déduit.** Le bouton est actif et le clic retourne sans appeler SaveMode.
- **Fonctions concernées.** `OpenRGBDevicePage::UpdateModeUi` et `on_DeviceSaveButton_clicked`.
- **Chemin d’exécution et déclenchement.** La zone sélectionnée expose un mode qui supporte la sauvegarde manuelle alors que le mode global actif ne l’expose pas. L’activation lit les flags du mode de zone, le clic lit les flags globaux.
- **Attendu.** L’action et son éligibilité doivent porter sur la même cible de sauvegarde.
- **Conséquences utilisateur.** Échec de sauvegarde silencieux.
- **Périphériques concernés.** Périphériques à modes par zone et capacités de sauvegarde divergentes. Aucun modèle réel qualifié pour ce cas.
- **B660-F.** Lien indirect. La B660-F actuelle utilise des modes globaux dans l’adaptateur Aura USB.
- **Moteur d’effets.** Toute future sauvegarde par zone doit définir la portée de l’action.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Contrôleur simulé mixte avec compteur SaveMode. Comparer les modes globaux et de zone, puis cliquer.
- **Correction proposée.** Partager le calcul de capacité et la cible. Exposer une opération de sauvegarde par zone uniquement quand le contrôleur la prend en charge.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Préserver la sauvegarde globale et automatique.
- **Tests nécessaires.** Q1, Q2, X1. Couvrir les deux drapeaux et l’absence de sauvegarde. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [OpenRGBDevicePage.cpp L1537](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L1537), [OpenRGBDevicePage.cpp L1601](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L1601), [OpenRGBDevicePage.cpp L1814](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L1814), [OpenRGBDevicePage.cpp L2232](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L2232).

## UI-005

**Les champs de couleur restent obsolètes après une commande externe**

- **Description et comportement observé ou déduit.** Le canevas et les champs RGB peuvent montrer des couleurs différentes jusqu’à un changement de sélection.
- **Fonctions concernées.** `OpenRGBDevicePage::UpdateInterface` et `UpdateLEDUi`.
- **Chemin d’exécution et déclenchement.** Une commande externe modifie les couleurs de la LED sélectionnée. UPDATELEDS demande le dessin du canevas sans relire les champs de couleur.
- **Attendu.** Mettre à jour la couleur de la sélection avec les mêmes données que le canevas, en conservant la saisie active selon la règle retenue.
- **Conséquences utilisateur.** Une ancienne couleur peut être réappliquée par inadvertance.
- **Périphériques concernés.** Contrôleurs à couleur par LED pilotés par SDK, plugin ou autre page.
- **B660-F.** Applicable en Direct avec un autre producteur actif.
- **Moteur d’effets.** Le moteur peut accentuer l’écart. Il doit définir ce que représentent les champs pendant le rendu.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Sélectionner une LED de couleur uniforme sur un contrôleur simulé. Modifier sa couleur via l’interface du contrôleur et publier UPDATELEDS. Comparer champs et canevas.
- **Correction proposée.** Rafraîchir les valeurs de la sélection à fréquence bornée, sans faire remonter une commande de couleur.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Le rafraîchissement doit préserver les éditions en cours.
- **Tests nécessaires.** L2, L3, R3. Vérifier les champs, le dessin et l’absence de commande en retour. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [OpenRGBDevicePage.cpp L825](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L825), [OpenRGBDevicePage.cpp L1031](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L1031), [OpenRGBDevicePage.cpp L2095](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L2095), [OpenRGBDevicePage.cpp L2438](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L2438), [NetworkClient.cpp L2519](../../NetworkClient.cpp#L2519), [NetworkClient.cpp L2553](../../NetworkClient.cpp#L2553).

## UI-006

**Le bouton Connect accepte une valeur de port sans validation**

- **Description et comportement observé ou déduit.** std::stoi peut lever une exception à la place du retour utilisateur. Un entier accepté mais hors plage du port est converti en unsigned short.
- **Fonctions concernées.** `OpenRGBClientInfoPage::OpenRGBClientInfoPage` et `on_ClientConnectButton_clicked`.
- **Chemin d’exécution et déclenchement.** Le champ de port est libre. L’utilisateur l’efface, saisit une valeur non numérique ou une valeur dépassant le type utilisé, puis clique sur Connect.
- **Attendu.** Contrôler le port entier de 1 à 65535 et laisser le champ modifiable en cas d’erreur.
- **Conséquences utilisateur.** Fermeture de l’application ou tentative vers un port différent du port saisi.
- **Périphériques concernés.** GUI client SDK, sur tous les systèmes.
- **B660-F.** Aucun lien direct avec la carte. Possibilité lors de l’usage du client de test Windows.
- **Moteur d’effets.** La configuration d’une source SDK doit signaler les erreurs avant de lancer une connexion.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Tester les champs de formulaire invalides et les bornes en simulation, avec un fournisseur de connexion factice.
- **Correction proposée.** Partager une validation entre état du bouton et gestionnaire de clic. Utiliser une conversion vérifiée avant le cast.
- **Complexité.** Faible.
- **Risque de régression.** Faible. Contrôler saisie clavier, langue et valeur par défaut.
- **Tests nécessaires.** X1. Valider port vide, valeur hors plage et deux bornes valides. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [OpenRGBClientInfoPage.cpp L37](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L37), [OpenRGBClientInfoPage.cpp L46](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L46), [OpenRGBClientInfoPage.cpp L309](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L309), [OpenRGBClientInfoPage.cpp L314](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L314), [OpenRGBClientInfoPage.cpp L320](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L320), [OpenRGBClientInfoPage.ui L18](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.ui#L18).

## ZONE-001

**La limite générique de taille dépend du plafond partagé**

- **Description et comportement observé ou déduit.** Le socle accepte une taille incohérente. L’effet final dépend de l’adaptateur et de sa propre validation.
- **Fonctions concernées.** `RGBController::ResizeZone` et `ConfigureZone`.
- **Chemin d’exécution et déclenchement.** Le contrôleur expose une taille configurable mais aucun plafond partagé. Une taille fournie hors des bornes est affectée à leds_count et transmise à DeviceConfigureZone. Un appel direct peut aussi appliquer une taille marquée personnalisée à une zone sans capacité correspondante.
- **Attendu.** Vérifier index, capacité, taille signée, minimum, maximum local et plafond partagé si présent avant toute mutation.
- **Conséquences utilisateur.** Topologie hors contrat, allocation ou reconfiguration refusée tardivement, selon le contrôleur.
- **Périphériques concernés.** Contrôleurs génériques redimensionnables et zones limitées aux effets.
- **B660-F.** Le plafond spécifique protège le chemin B660-F, qui doit conserver ses bornes et son zéro explicite.
- **Moteur d’effets.** Les producteurs dépendent de tailles validées avant de dimensionner les trames.
- **Gravité.** P1.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Simuler une zone générique de maximum connu et observer le résultat d’une demande modérément supérieure. Utiliser une zone factice sans transport.
- **Correction proposée.** Appliquer des bornes communes à chaque source, puis les validations spécifiques, avec un résultat explicite.
- **Complexité.** Moyenne.
- **Risque de régression.** Élevé. Préserver les anciennes configurations, tailles fixes et tailles limitées aux effets.
- **Tests nécessaires.** C1, C2, R2, X1. Vérifier bornes, zéro, flags et intégrité des autres zones. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [RGBController.cpp L2229](../../RGBController/RGBController.cpp#L2229), [RGBController.cpp L2259](../../RGBController/RGBController.cpp#L2259), [RGBController.cpp L2269](../../RGBController/RGBController.cpp#L2269), [RGBController.cpp L2281](../../RGBController/RGBController.cpp#L2281), [RGBController.cpp L2342](../../RGBController/RGBController.cpp#L2342), [RGBController.cpp L2352](../../RGBController/RGBController.cpp#L2352), [RGBController_AsusAuraUSB.cpp L350](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp#L350).

## ZONE-002

**Le compte physique sert à borner un tampon logique réduit**

- **Description et comportement observé ou déduit.** Un accès au-delà de la couleur logique peut atteindre une zone voisine ou dépasser le tampon. La page classique vérifie déjà GetLEDsInZone dans le chemin de lecture étudié.
- **Fonctions concernées.** `RGBController::GetZoneColor, SetZoneColor, LEDsInZone` et `SetupColors`.
- **Chemin d’exécution et déclenchement.** Une zone marquée EFFECTS_ONLY représente plusieurs LED physiques par une seule couleur logique. Les accès unitaires vérifient leds_count alors que SetupColors n’alloue qu’une couleur pour cette zone.
- **Attendu.** Borner les accès par la taille logique et distinguer le compte physique destiné aux effets.
- **Conséquences utilisateur.** Couleur voisine affectée ou accès mémoire invalide par un autre consommateur de l’interface.
- **Périphériques concernés.** Cartes MSI 185 et 761 en mode Direct par zone, entre autres consommateurs de cette capacité.
- **B660-F.** Pas de chemin Aura USB équivalent identifié.
- **Moteur d’effets.** Contrat essentiel pour que chaque zone possède sa propre plage de couleurs.
- **Gravité.** P1.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Revue défensive du contrat. Vérifier que les tests d’interface distinguent compte physique et nombre de valeurs logiques.
- **Correction proposée.** Centraliser la taille logique et son offset dans une plage bornée. Aligner la documentation SDK et plugin.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Préserver les périphériques à une couleur par zone.
- **Tests nécessaires.** C2, R2, X1. Vérifier la taille de plage et l’indépendance d’une zone voisine. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [RGBController.cpp L265](../../RGBController/RGBController.cpp#L265), [RGBController.cpp L1025](../../RGBController/RGBController.cpp#L1025), [RGBController.cpp L2407](../../RGBController/RGBController.cpp#L2407), [RGBController.cpp L2424](../../RGBController/RGBController.cpp#L2424), [OpenRGBDevicePage.cpp L1031](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L1031), [RGBController_MSIMotherboard185.cpp L168](../../Controllers/MSIMotherboardController/MSIMotherboard185Controller/RGBController_MSIMotherboard185.cpp#L168), [RGBController_MSIMotherboard185.cpp L242](../../Controllers/MSIMotherboardController/MSIMotherboard185Controller/RGBController_MSIMotherboard185.cpp#L242).

## ZONE-003

**Les couleurs suivent les offsets globaux lors d’un redimensionnement générique**

- **Description et comportement observé ou déduit.** Les entrées de l’ancien vecteur restent aux mêmes positions absolues. La seconde zone pointe sur une autre portion après déplacement.
- **Fonctions concernées.** `RGBController::SetupColors` et `RGBController_MSIMotherboard185::DeviceConfigureZone`.
- **Chemin d’exécution et déclenchement.** Une zone précède une seconde zone peuplée. Le code générique redimensionne le vecteur plat puis recalcule les offsets. Le chemin MSI 185 reconstruit les zones et appelle ce code.
- **Attendu.** Préserver les couleurs par identité de zone quand seules des tailles changent.
- **Conséquences utilisateur.** Les couleurs voisines peuvent se décaler ou être perdues.
- **Périphériques concernés.** Adaptateurs utilisant SetupColors sans remappage ni relecture complète. Exemple MSI 185 pour les transitions sans relecture GetDeviceConfig.
- **B660-F.** Le chemin Aura USB copie et remet explicitement les couleurs par zone.
- **Moteur d’effets.** Une trame ou un cache doit suivre l’identité de zone à chaque changement de géométrie.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Sur un contrôleur simulé à deux zones, donner une couleur distincte à chacune et agrandir la première. Comparer la couleur relative de la seconde.
- **Correction proposée.** Factoriser le remappage par zone et définir l’initialisation des nouvelles LED, avec opt-in pour les adaptateurs qui relisent le matériel.
- **Complexité.** Moyenne.
- **Risque de régression.** Élevé. Les adaptateurs définissent diversement leur topologie et leur état de départ.
- **Tests nécessaires.** C1, R2, L6, X1. Tester hausse, baisse, zéro et taille totale constante. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [RGBController.cpp L2424](../../RGBController/RGBController.cpp#L2424), [RGBController.cpp L2442](../../RGBController/RGBController.cpp#L2442), [RGBController.cpp L2451](../../RGBController/RGBController.cpp#L2451), [RGBController_MSIMotherboard185.cpp L251](../../Controllers/MSIMotherboardController/MSIMotherboard185Controller/RGBController_MSIMotherboard185.cpp#L251), [RGBController_MSIMotherboard185.cpp L254](../../Controllers/MSIMotherboardController/MSIMotherboard185Controller/RGBController_MSIMotherboard185.cpp#L254), [RGBController_AsusAuraUSB.cpp L335](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp#L335).

## ZONE-004

**La taille d’une carte matricielle JSON est déduite avant de valider sa table**

- **Description et comportement observé ou déduit.** La seule présence des clés précède l’allocation et la copie. Le dialogue de carte utilise lui aussi le produit déclaré comme invariant.
- **Fonctions concernées.** `RGBController::SetMatrixMapDescriptionJSON` et `OpenRGBZoneEditorDialog::on_ImportConfigurationButton_clicked`.
- **Chemin d’exécution et déclenchement.** L’import de configuration d’une zone contient une carte dont les dimensions et la table de cellules ne concordent pas. Le décodeur effectue l’allocation et indexe selon le produit des dimensions.
- **Attendu.** Valider ensemble le type, les dimensions, le nombre de cellules et la plage de leurs références avant d’appliquer la carte.
- **Conséquences utilisateur.** Import rejeté tardivement, interrompu ou incohérent selon le chemin et la valeur.
- **Périphériques concernés.** Zones et segments matriciels chargés depuis JSON.
- **B660-F.** Conditionnel à l’import d’une carte sur une zone ou un segment configuré en matrice.
- **Moteur d’effets.** Le rendu d’effets matriciels a besoin d’un contrat unique pour géométrie, cellules vides et LED.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Évaluer défensivement l’invariant dimensions et table. Tester le validateur sur cartes valides et discordances ordinaires dans des fixtures en mémoire.
- **Correction proposée.** Définir une construction de carte vérifiée et publier la géométrie uniquement après validation complète de l’import.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Préserver les cartes trouées et les variantes matricielles.
- **Tests nécessaires.** L6, C2, R2. Vérifier cartes vides, partielles et segments avec offsets. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [RGBController.cpp L4493](../../RGBController/RGBController.cpp#L4493), [RGBController.cpp L4504](../../RGBController/RGBController.cpp#L4504), [RGBController.cpp L4508](../../RGBController/RGBController.cpp#L4508), [OpenRGBZoneEditorDialog.cpp L689](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L689), [OpenRGBZoneEditorDialog.cpp L752](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L752), [OpenRGBMatrixMapEditorDialog.cpp L87](../../qt/OpenRGBMatrixMapEditorDialog/OpenRGBMatrixMapEditorDialog.cpp#L87), [OpenRGBMatrixMapEditorDialog.cpp L97](../../qt/OpenRGBMatrixMapEditorDialog/OpenRGBMatrixMapEditorDialog.cpp#L97).

## MODE-001

**Le chargement de profil traite le mode global actif comme un index portable**

- **Description et comportement observé ou déduit.** Le mode actif peut désigner un autre mode et les contrôleurs qui indexent directement leur vector dépendent d’un invariant que ce chemin ne vérifie pas.
- **Fonctions concernées.** `ProfileManager::LoadControllerFromListWithOptions, RGBController::GetActiveMode` et `RGBController_AuraUSB::DeviceUpdateMode`.
- **Chemin d’exécution et déclenchement.** Le nombre de modes correspond mais leur identité à un index diffère, ou l’état sauvegardé contient un index invalide. Les réglages de modes sont comparés individuellement puis active_mode est copié sans validation par SetActiveMode.
- **Attendu.** Résoudre une identité compatible, valider la plage et appliquer la même transition que l’interface.
- **Conséquences utilisateur.** Rendu différent du profil et instabilité possible selon l’adaptateur.
- **Périphériques concernés.** Contrôleurs à liste de modes, surtout après changement de catalogue.
- **B660-F.** Aura USB lit directement modes[active_mode]. Aucun incident d’origine attribué à ce chemin.
- **Moteur d’effets.** Un démarrage d’effet exige une transition validée avant la première trame.
- **Gravité.** P1.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Simuler deux catalogues de même taille avec deux modes valides intervertis. Comparer l’identité attendue après chargement.
- **Correction proposée.** Valider avant application, résoudre par identité et centraliser la transition globale. Signaler les incompatibilités.
- **Complexité.** Moyenne.
- **Risque de régression.** Élevé. Tenir compte des profils anciens et des noms ou capacités qui évoluent.
- **Tests nécessaires.** L3, C2, X1. Vérifier catalogue stable, réordonné et valeurs rejetées au niveau du validateur. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [ProfileManager.cpp L1501](../../ProfileManager.cpp#L1501), [ProfileManager.cpp L1505](../../ProfileManager.cpp#L1505), [ProfileManager.cpp L1528](../../ProfileManager.cpp#L1528), [RGBController.cpp L1439](../../RGBController/RGBController.cpp#L1439), [RGBController.cpp L1457](../../RGBController/RGBController.cpp#L1457), [RGBController_AsusAuraUSB.cpp L392](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp#L392).

## MODE-002

**Un mode global exclusif laisse des modes de zone actifs via SDK**

- **Description et comportement observé ou déduit.** Les champs de mode de zone restent actifs côté contrôleur après la commande SDK. Le catalogue peut néanmoins masquer ces choix dans Qt.
- **Fonctions concernées.** `RGBController::SetActiveMode` et `NetworkServer::ProcessRequest_RGBController_UpdateSaveMode`.
- **Chemin d’exécution et déclenchement.** L’interface locale passe par SetActiveMode qui remet les zones en héritage pour MODE_FLAG_REQUIRES_ENTIRE_DEVICE. Le serveur SDK applique les nouvelles valeurs puis écrit directement active_mode.
- **Attendu.** Appliquer les mêmes invariants avec un mode global exclusif quelle que soit la source.
- **Conséquences utilisateur.** Divergence entre état affiché, état sérialisé et mode appliqué selon l’adaptateur.
- **Périphériques concernés.** Contrôleurs à modes globaux et par zone. Plusieurs modes CMARGB Gen2 A1 sont exclusifs.
- **B660-F.** La B660-F actuelle n’expose pas de modes autonomes par zone.
- **Moteur d’effets.** Un moteur doit arbitrer entre propriété globale et propriété de chaque zone dans la même transition.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Utiliser des commandes valides sur un contrôleur simulé mixte et comparer les modes stockés après la même sélection locale et SDK.
- **Correction proposée.** Unifier la transition globale sous un verrou cohérent et publier une notification de l’état final.
- **Complexité.** Moyenne.
- **Risque de régression.** Élevé. Vérifier SaveMode, remise en héritage et SDK anciens.
- **Tests nécessaires.** L3, R3, X1. Contrôler Direct exclusif, zones et reprise du mode global. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [RGBController.cpp L1457](../../RGBController/RGBController.cpp#L1457), [RGBController.cpp L1475](../../RGBController/RGBController.cpp#L1475), [NetworkServer.cpp L3220](../../NetworkServer.cpp#L3220), [NetworkServer.cpp L3244](../../NetworkServer.cpp#L3244), [NetworkServer.cpp L3260](../../NetworkServer.cpp#L3260), [OpenRGBDevicePage.cpp L1465](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L1465), [RGBController_CMARGBGen2A1Controller.cpp L257](../../Controllers/CoolerMasterController/CMARGBGen2A1Controller/RGBController_CMARGBGen2A1Controller.cpp#L257).

## MODE-003

**Le cache Aura accepte une transition dont le transport a échoué**

- **Description et comportement observé ou déduit.** Le code marque le mode initialisé malgré l’échec. La divergence de la sortie réelle dépend du firmware et du point de coupure.
- **Fonctions concernées.** `RGBController_AuraUSB::DeviceUpdateMode, AuraMainboardController::SetMode` et `SendEffect`.
- **Chemin d’exécution et déclenchement.** Une écriture d’effet échoue après détection. WriteReport renvoie un booléen mais SetMode ignore le résultat de SendEffect. initializedMode est positionné par l’adaptateur avant les envois.
- **Attendu.** Propager le résultat et conserver un état à réconcilier si une transition échoue.
- **Conséquences utilisateur.** Logiciel en Direct avec sortie matériel potentiellement dans un autre mode, ou transition partielle entre zones.
- **Périphériques concernés.** Carte mère Aura USB, chemins d’effet proches à vérifier séparément.
- **B660-F.** Applicable aux transitions normales de la B660-F. Initialisation D1 distincte.
- **Moteur d’effets.** Le moteur pourrait publier des trames alors que le mode Direct n’est pas confirmé.
- **Gravité.** P1.
- **Niveau de preuve.** Probable.
- **Reproduction ou vérification.** Injecter un échec d’écriture simulé après détection, demander une transition puis contrôler le statut et les envois suivants.
- **Correction proposée.** Propager le résultat par zone pour conserver l’état demandé et l’état appliqué, avec réessai borné et diagnostic.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Éviter les boucles de retry et préserver les autres variantes Aura.
- **Tests nécessaires.** D1, R1, L3, R3, puis H2 sur les transitions normales après validation. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [RGBController_AsusAuraUSB.cpp L358](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp#L358), [RGBController_AsusAuraUSB.cpp L392](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp#L392), [AsusAuraMainboardController.cpp L279](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/AsusAuraMainboardController.cpp#L279), [AsusAuraMainboardController.cpp L292](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/AsusAuraMainboardController.cpp#L292), [AsusAuraMainboardController.cpp L335](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/AsusAuraMainboardController.cpp#L335), [AsusAuraUSBController.cpp L89](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/AsusAuraUSBController.cpp#L89).

## PROFILE-001

**Une sauvegarde peut tronquer le fichier et annoncer un succès**

- **Description et comportement observé ou déduit.** Les méthodes de profil peuvent retourner true avec un fichier absent ou incomplet. Les réglages ne signalent pas tous les états d’échec de flux.
- **Fonctions concernées.** `ProfileManager::SaveProfileFromJSON, SaveConfiguration` et `SettingsManager::SaveSettings`.
- **Chemin d’exécution et déclenchement.** L’enregistrement ouvre la destination en sortie avant d’avoir terminé la sérialisation. Les flux sont fermés sans vérification complète du résultat d’écriture et de fermeture.
- **Attendu.** Conserver le dernier fichier valide jusqu’au remplacement réussi et remonter l’erreur.
- **Observation en simulation.** Le contrôle ciblé a constaté un retour true lorsque la destination était un répertoire.
- **Conséquences utilisateur.** Perte de taille de zone, de profil et de préférences après redémarrage.
- **Périphériques concernés.** Toutes les installations, y compris client local qui délègue au serveur.
- **B660-F.** Impact direct sur Configuration.json et la persistance des trois en-têtes.
- **Moteur d’effets.** Les états d’effets sauvegardés souffriraient de la même perte.
- **Gravité.** P1.
- **Niveau de preuve.** Confirmé pour le faux succès du profil JSON. Les autres écritures et le risque de troncature sont établis par lecture du code.
- **Reproduction ou vérification.** Dans un dossier temporaire, rendre le chemin de sortie indisponible en utilisant un répertoire au nom de la destination. Comparer le résultat et l’état du fichier. Garder les essais de coupure distincts.
- **Correction proposée.** Écriture atomique via fichier temporaire voisin, vérification du flux, remplacement compatible par plateforme et remontée de statut.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Vérifier remplacement Windows, clients locaux et migration.
- **Tests nécessaires.** C1, C2, X1, L5. Ajouter des échecs d’ouverture, d’écriture et de remplacement. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [ProfileManager.cpp L828](../../ProfileManager.cpp#L828), [ProfileManager.cpp L840](../../ProfileManager.cpp#L840), [ProfileManager.cpp L921](../../ProfileManager.cpp#L921), [ProfileManager.cpp L927](../../ProfileManager.cpp#L927), [ProfileManager.cpp L1018](../../ProfileManager.cpp#L1018), [SettingsManager.cpp L395](../../SettingsManager.cpp#L395), [SettingsManager.cpp L406](../../SettingsManager.cpp#L406).

## PROFILE-002

**Le nom actif peut masquer un chargement partiel**

- **Description et comportement observé ou déduit.** La sélection peut afficher le profil chargé avec des couleurs ou configurations laissées en place. Le rejet du plafond partagé renvoie false au niveau contrôleur, sans retour agrégé.
- **Fonctions concernées.** `ProfileManager::LoadProfileWithOptions` et `LoadControllerFromListWithOptions`.
- **Chemin d’exécution et déclenchement.** Un profil valide fait référence à un périphérique absent ou à une topologie incompatible. Le chargement ignore le résultat par contrôleur et active le nom après la boucle. Certains écarts de taille ou de catalogue sont sautés dans le contrôleur.
- **Attendu.** Afficher le résultat par périphérique ou zone et distinguer les profils actifs qui gardent volontairement des périphériques absents.
- **Conséquences utilisateur.** L’utilisateur croit avoir restauré l’ensemble des réglages.
- **Périphériques concernés.** Tous les périphériques et plateformes.
- **B660-F.** Les tailles qui franchissent le plafond agrégé peuvent être rejetées alors que le profil reste nommé actif.
- **Moteur d’effets.** Reprise potentiellement incohérente entre zones et paramètres d’effets.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Charger un profil avec deux contrôleurs factices dont un absent, puis avec la topologie d’un présent modifiée. Relever état et feedback.
- **Correction proposée.** Retour agrégé avec états appliqué, partiel, absent et incompatible. Définir les règles de réapplication à la reconnexion.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Préserver la couleur de base, les profils automatiques et le chargement à chaud.
- **Tests nécessaires.** C2, R3, X1. Couvrir absence, retour d’un périphérique et restauration partielle. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [ProfileManager.cpp L1400](../../ProfileManager.cpp#L1400), [ProfileManager.cpp L1496](../../ProfileManager.cpp#L1496), [ProfileManager.cpp L1535](../../ProfileManager.cpp#L1535), [ProfileManager.cpp L1591](../../ProfileManager.cpp#L1591), [ProfileManager.cpp L1699](../../ProfileManager.cpp#L1699), [ProfileManager.cpp L1706](../../ProfileManager.cpp#L1706), [ProfileManager.cpp L1730](../../ProfileManager.cpp#L1730), [OpenRGBDialog.cpp L2122](../../qt/OpenRGBDialog/OpenRGBDialog.cpp#L2122).

## PROFILE-003

**Un profil illisible laisse le choix Qt sans explication immédiate**

- **Description et comportement observé ou déduit.** Le code préserve l’ancien profil actif en mémoire et journalise l’échec, tandis que le choix fait dans le ComboBox n’est pas rétabli par le gestionnaire.
- **Fonctions concernées.** `OpenRGBDialog::on_ProfileBox_currentIndexChanged` et `ProfileManager::LoadProfileWithOptions`.
- **Chemin d’exécution et déclenchement.** Un profil listé devient illisible après le rafraîchissement de la liste. Le ComboBox change, LoadProfile peut retourner false et le gestionnaire ignore le résultat.
- **Attendu.** Rétablir la sélection du profil effectif et afficher l’échec.
- **Conséquences utilisateur.** L’affichage peut induire l’utilisateur en erreur avant une sauvegarde ou une modification.
- **Périphériques concernés.** GUI locale. Vérification du retour distant à traiter séparément.
- **B660-F.** Applicable à la GUI Windows de la carte.
- **Moteur d’effets.** Une interface d’effets peut rester attachée au profil précédent malgré le choix affiché.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Dans un dossier temporaire, retirer un profil après sa mise en liste, puis le choisir via Qt et comparer la sélection au profil actif.
- **Correction proposée.** Rétablir le choix avec blocage des signaux et afficher l’erreur de chargement.
- **Complexité.** Faible.
- **Risque de régression.** Moyen. Couvrir le client local et les notifications asynchrones.
- **Tests nécessaires.** X1, R3. Vérifier profil disparu, JSON invalide et profil intact. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [OpenRGBDialog.cpp L2122](../../qt/OpenRGBDialog/OpenRGBDialog.cpp#L2122), [OpenRGBDialog.cpp L2139](../../qt/OpenRGBDialog/OpenRGBDialog.cpp#L2139), [ProfileManager.cpp L469](../../ProfileManager.cpp#L469), [ProfileManager.cpp L1629](../../ProfileManager.cpp#L1629), [ProfileManager.cpp L1636](../../ProfileManager.cpp#L1636), [ProfileManager.cpp L1740](../../ProfileManager.cpp#L1740).

## PROFILE-004

**La migration archive l’ancien format sans vérifier la sauvegarde**

- **Description et comportement observé ou déduit.** Après un échec de sortie, la source peut être déplacée en .bak et écartée d’une nouvelle migration automatique.
- **Fonctions concernées.** `ProfileManager::MigrateLegacyProfiles` et `RenameLegacyProfile`.
- **Chemin d’exécution et déclenchement.** La conversion de sizes.ors écrit Configuration.json puis renomme l’ancien fichier. Pour .orp, SaveProfileCustom est suivi du même archivage sans examiner le résultat.
- **Attendu.** Archiver seulement après conversion écrite et relue avec succès.
- **Conséquences utilisateur.** La récupération reste possible à partir de la sauvegarde, mais le prochain lancement peut afficher des valeurs par défaut.
- **Périphériques concernés.** Installations qui importent les anciens profils et tailles.
- **B660-F.** Applicable si les tailles de la B660-F proviennent de données anciennes.
- **Moteur d’effets.** Un changement de format d’effets exige une migration réessayable.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Sur des fixtures anciennes en dossier temporaire, rendre uniquement la destination JSON indisponible et observer le statut d’archivage.
- **Correction proposée.** Vérifier commit atomique, lisibilité et cohérence avant archivage. Journaliser et réessayer la migration en cas d’échec.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Préserver les archives existantes et la priorité du JSON déjà présent.
- **Tests nécessaires.** C2, X1. Import .ors et .orp valides, arrêt intermédiaire et nouvelle tentative. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [ProfileManager.cpp L1067](../../ProfileManager.cpp#L1067), [ProfileManager.cpp L1102](../../ProfileManager.cpp#L1102), [ProfileManager.cpp L1108](../../ProfileManager.cpp#L1108), [ProfileManager.cpp L1153](../../ProfileManager.cpp#L1153), [ProfileManager.cpp L1158](../../ProfileManager.cpp#L1158), [ProfileManager.cpp L1161](../../ProfileManager.cpp#L1161), [ProfileManager.cpp L1774](../../ProfileManager.cpp#L1774).

## PROFILE-005

**La lecture JSON vérifie la syntaxe mais applique l’état avant validation de sa structure**

- **Description et comportement observé ou déduit.** La capture d’exceptions ne couvre que la lecture syntaxique. La conversion et l’affectation du profil actif n’ont pas de traitement équivalent dans ce chemin.
- **Fonctions concernées.** `ProfileManager::ReadProfileFileJSON, GetControllerListFromProfileJson` et `LoadProfileWithOptions`.
- **Chemin d’exécution et déclenchement.** Le fichier contient du JSON syntaxiquement valide avec un champ de contrôleur ou de couleur de base de type incompatible. La collection active est effacée avant la conversion des données du nouveau profil.
- **Attendu.** Valider le schéma et la version, construire un état temporaire et conserver le profil courant en cas d’échec.
- **Conséquences utilisateur.** Perte de l’état précédent ou échec de chargement difficile à diagnostiquer.
- **Périphériques concernés.** Profils JSON locaux et données consommées par le même chargeur.
- **B660-F.** Applicable à tout profil B660-F modifié ou issu d’une autre version.
- **Moteur d’effets.** Les futures données d’effets doivent avoir une version et une validation avant activation.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Vérifier en mémoire les erreurs de type dans les profils et le maintien de la sélection précédente sur échec. Inclure un fichier de version future dans le plan de compatibilité.
- **Correction proposée.** Séparer le décodage, la validation de version et l’application. Donner un statut d’échec aux appelants.
- **Complexité.** Élevée.
- **Risque de régression.** Élevé. Préserver les anciens JSON et déterminer les champs optionnels.
- **Tests nécessaires.** C2, R3, X1. Contrôler la conservation de l’état actif et la compatibilité des versions. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [ProfileManager.cpp L326](../../ProfileManager.cpp#L326), [ProfileManager.cpp L337](../../ProfileManager.cpp#L337), [ProfileManager.cpp L1636](../../ProfileManager.cpp#L1636), [ProfileManager.cpp L1646](../../ProfileManager.cpp#L1646), [ProfileManager.cpp L1661](../../ProfileManager.cpp#L1661), [ProfileManager.cpp L1667](../../ProfileManager.cpp#L1667), [ProfileManager.cpp L1740](../../ProfileManager.cpp#L1740), [ProfileManager.cpp L1754](../../ProfileManager.cpp#L1754), [RGBController.cpp L4334](../../RGBController/RGBController.cpp#L4334).

## HID-001

**Des adaptateurs Aura périphériques interprètent des lectures HID non vérifiées**

- **Description et comportement observé ou déduit.** La souris utilise un tableau de sortie non initialisé. Les chemins d’échec et de réponse courte atteignent la lecture du tableau. Une réponse absente peut bloquer selon le backend.
- **Fonctions concernées.** `AuraMouseController::GetVersion, avec motifs analogues dans AuraMousematController` et `AuraHeadsetStandController`.
- **Chemin d’exécution et déclenchement.** La récupération de version reconstruit une chaîne depuis un tampon de sortie dont la longueur de lecture, le délai et l’état ne sont pas examinés.
- **Attendu.** Limiter l’attente, contrôler écriture et longueur, puis utiliser seulement des octets validés.
- **Conséquences utilisateur.** Détection retardée ou version incohérente.
- **Périphériques concernés.** Souris Aura vérifiée. Tapis, support de casque et claviers Aura ont des lectures à trier séparément.
- **B660-F.** Le chemin carte mère audité utilise des lectures avec délai et validation. Effet indirect lors d’un scan avec d’autres périphériques.
- **Moteur d’effets.** Un détecteur bloqué retarde la disponibilité des contrôleurs pour le moteur.
- **Gravité.** P1.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Vérifier en mémoire les réponses de version valides et les statuts d’erreur du transport simulé, sans brancher de périphérique.
- **Correction proposée.** Réutiliser les principes de délai, longueur et statut du chemin Aura carte mère en préservant les variantes de protocole.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Préserver les différents formats de version sans fil.
- **Tests nécessaires.** D1, D2, X1. Vérifier l’échec contrôlé et le réessai. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [AsusAuraMouseController.cpp L54](../../Controllers/AsusAuraUSBController/AsusAuraMouseController/AsusAuraMouseController.cpp#L54), [AsusAuraMouseController.cpp L63](../../Controllers/AsusAuraUSBController/AsusAuraMouseController/AsusAuraMouseController.cpp#L63), [AsusAuraMouseController.cpp L71](../../Controllers/AsusAuraUSBController/AsusAuraMouseController/AsusAuraMouseController.cpp#L71), [AsusAuraMousematController.cpp L62](../../Controllers/AsusAuraUSBController/AsusAuraMousematController/AsusAuraMousematController.cpp#L62), [AsusAuraHeadsetStandController.cpp L62](../../Controllers/AsusAuraUSBController/AsusAuraHeadsetStandController/AsusAuraHeadsetStandController.cpp#L62).

## HID-002

**Trois gestionnaires se détruisent dans leur constructeur**

- **Description et comportement observé ou déduit.** Le chemin de seconde construction se détruit dans le constructeur. Le destructeur de DetectionManager utilise notamment le thread après cette sortie anticipée. La fréquence en démarrage normal reste inconnue.
- **Fonctions concernées.** `DetectionManager::DetectionManager, ResourceManager::ResourceManager` et `LogManager::LogManager`.
- **Chemin d’exécution et déclenchement.** Les trois constructeurs réagissent à une instance déjà publiée par delete this. Les accesseurs utilisent un test du pointeur suivi d’une allocation sans mécanisme d’initialisation unique apparent.
- **Attendu.** Construire une fois, publier après initialisation et définir la durée de vie du singleton.
- **Conséquences utilisateur.** Plantation ou gestionnaire partiellement accessible en cas de création concurrente.
- **Périphériques concernés.** Tous les périphériques et modes de démarrage.
- **B660-F.** Le code est commun à l’application Windows et au banc macOS.
- **Moteur d’effets.** Éliminer l’exposition d’instances partielles avant d’ajouter des travailleurs.
- **Gravité.** P1.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Inspecter les chemins d’initialisation et vérifier l’unicité via un test de démarrage simulé, avec les transports désactivés.
- **Correction proposée.** Utiliser une initialisation unique adaptée à l’ordre des dépendances et aux destructions existantes. Revoir la réentrance pendant la construction.
- **Complexité.** Élevée.
- **Risque de régression.** Élevé. Les gestionnaires se référencent au démarrage et à l’arrêt.
- **Tests nécessaires.** Q3, L4, X1. Tester réentrance et démarrage simultané de consommateurs factices. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [DetectionManager.cpp L136](../../DetectionManager.cpp#L136), [DetectionManager.cpp L153](../../DetectionManager.cpp#L153), [DetectionManager.cpp L176](../../DetectionManager.cpp#L176), [DetectionManager.cpp L180](../../DetectionManager.cpp#L180), [DetectionManager.cpp L208](../../DetectionManager.cpp#L208), [ResourceManager.cpp L182](../../ResourceManager.cpp#L182), [ResourceManager.cpp L199](../../ResourceManager.cpp#L199), [ResourceManager.cpp L356](../../ResourceManager.cpp#L356), [ResourceManager.cpp L378](../../ResourceManager.cpp#L378), [LogManager.cpp L42](../../LogManager.cpp#L42), [LogManager.cpp L58](../../LogManager.cpp#L58), [LogManager.cpp L77](../../LogManager.cpp#L77).

## HID-003

**L’inventaire HID perd le pointeur de tête de son énumération**

- **Description et comportement observé ou déduit.** La liste allouée reste sans propriétaire à la sortie.
- **Fonctions concernées.** `ResourceManager::GetHIDDeviceInfo` et `OpenRGBHardwareIDsDialog::show`.
- **Chemin d’exécution et déclenchement.** L’inventaire local appelle hid_enumerate, avance le seul pointeur parcouru et retourne les copies sans libération de l’énumération.
- **Attendu.** Libérer la liste HID une fois les copies effectuées.
- **Conséquences utilisateur.** Fuite croissante à chaque actualisation de l’inventaire, selon le nombre d’entrées.
- **Périphériques concernés.** Inventaire HID local de toutes les plateformes qui empruntent cette branche.
- **B660-F.** Impact marginal si l’outil d’inventaire sert aux essais Windows répétés.
- **Moteur d’effets.** Aucun impact direct sur l’exécution des effets.
- **Gravité.** P3.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Fournir au getter une énumération en mémoire, compter allocations et libérations sur plusieurs appels.
- **Correction proposée.** Conserver la tête avec un propriétaire RAII qui appelle hid_free_enumeration.
- **Complexité.** Faible.
- **Risque de régression.** Faible. Vérifier les chemins local et délégué.
- **Tests nécessaires.** D1, X1. Tester liste vide, liste peuplée et inventaires répétés. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [ResourceManager.cpp L414](../../ResourceManager.cpp#L414), [ResourceManager.cpp L425](../../ResourceManager.cpp#L425), [ResourceManager.cpp L427](../../ResourceManager.cpp#L427), [ResourceManager.cpp L444](../../ResourceManager.cpp#L444), [OpenRGBHardwareIDsDialog.cpp L58](../../qt/OpenRGBHardwareIDsDialog/OpenRGBHardwareIDsDialog.cpp#L58).

## THREAD-001

**Le profil écrit dans les buffers lus par le travailleur du contrôleur**

- **Description et comportement observé ou déduit.** Les écritures brutes contournent les protections des setters. Une trame peut être lue en même temps que ses valeurs sont remplacées.
- **Fonctions concernées.** `ProfileManager::LoadControllerFromListWithOptions` et `RGBController::DeviceCallThreadFunction`.
- **Chemin d’exécution et déclenchement.** Un profil est chargé pendant que le travailleur exécute une mise à jour. Celui-ci prend AccessMutex en lecture. Les affectations directes de modes, couleurs et segments dans le profil ne prennent pas le verrou correspondant.
- **Attendu.** Valider et appliquer le profil comme une transaction synchronisée, puis lancer les mises à jour utiles.
- **Conséquences utilisateur.** État partiel visible, conditions de concurrence et invalidation possible d’un vecteur.
- **Périphériques concernés.** Contrôleurs avec un producteur actif. Le chemin Aura lit effectivement modes et couleurs depuis le travailleur.
- **B660-F.** Applicable à la B660-F pendant chargement et rendu ou mise à jour précédente.
- **Moteur d’effets.** Conflit direct avec la publication des trames et la mise en pause des producteurs.
- **Gravité.** P1.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Utiliser un contrôleur factice avec verrou et barrières de test. Vérifier la cohérence des générations lors d’un chargement pendant un rendu normal.
- **Correction proposée.** Préparer un état en dehors du verrou, le publier sous verrou exclusif et émettre les callbacks une fois l’état cohérent.
- **Complexité.** Élevée.
- **Risque de régression.** Élevé. L’ordre des callbacks Qt, du SDK et des plugins fait partie du comportement.
- **Tests nécessaires.** C2, R2, R3, X1. Profils sous trafic simulé, vérification des couleurs par zone et du temps d’arrêt. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [ProfileManager.cpp L1477](../../ProfileManager.cpp#L1477), [ProfileManager.cpp L1514](../../ProfileManager.cpp#L1514), [ProfileManager.cpp L1519](../../ProfileManager.cpp#L1519), [ProfileManager.cpp L1528](../../ProfileManager.cpp#L1528), [ProfileManager.cpp L1537](../../ProfileManager.cpp#L1537), [ProfileManager.cpp L1570](../../ProfileManager.cpp#L1570), [RGBController.cpp L2140](../../RGBController/RGBController.cpp#L2140), [RGBController.cpp L2161](../../RGBController/RGBController.cpp#L2161), [RGBController_AsusAuraUSB.cpp L358](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp#L358), [RGBController_AsusAuraUSB.cpp L392](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp#L392).

## THREAD-002

**Le profil copie une liste de pointeurs sans protection de durée de vie**

- **Description et comportement observé ou déduit.** Le verrou d’écriture ne protège pas la copie concurrente. La copie de pointeurs ne prolonge pas leur vie quand la détection libère les contrôleurs.
- **Fonctions concernées.** `ResourceManager::GetRGBControllers, UpdateDeviceList, ProfileManager::LoadProfileWithOptions` et `DetectionManager::ProcessCleanup`.
- **Chemin d’exécution et déclenchement.** Un chargement de profil chevauche une redétection ou le retrait d’un contrôleur. Le getter fournit la liste mutable par référence, la reconstruction la modifie sous un verrou local au gestionnaire et le profil copie la liste sans ce verrou.
- **Attendu.** Fournir au lecteur une liste cohérente et maintenir les contrôleurs vivants jusqu’à la fin des opérations autorisées.
- **Conséquences utilisateur.** Plantation ou application du profil sur une liste en transition.
- **Périphériques concernés.** Tous les contrôleurs locaux. Les durées de vie réseau et plugin appellent la même vérification.
- **B660-F.** Applicable au rescan B660-F pendant un chargement.
- **Moteur d’effets.** Un moteur qui conserve des pointeurs de zone doit obtenir une durée de vie explicite et s’arrêter à la génération de retrait.
- **Gravité.** P1.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Vérifier par barrières, avec des objets factices, qu’un retrait attend la fin d’une opération de profil déjà autorisée.
- **Correction proposée.** Introduire une publication de liste immuable et une durée de vie explicite des opérations. Arrêter les producteurs avant retrait.
- **Complexité.** Élevée.
- **Risque de régression.** Élevé. Auditer tous les détenteurs et éviter une attente croisée avec Qt.
- **Tests nécessaires.** Q3, L4, R3, X1. Retirer et remplacer un contrôleur pendant une opération simulée. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [ResourceManager.cpp L578](../../ResourceManager.cpp#L578), [ResourceManager.cpp L972](../../ResourceManager.cpp#L972), [ResourceManager.cpp L979](../../ResourceManager.cpp#L979), [ResourceManager.cpp L1062](../../ResourceManager.cpp#L1062), [ProfileManager.cpp L1699](../../ProfileManager.cpp#L1699), [ProfileManager.cpp L1706](../../ProfileManager.cpp#L1706), [DetectionManager.cpp L1750](../../DetectionManager.cpp#L1750), [DetectionManager.cpp L1769](../../DetectionManager.cpp#L1769), [DetectionManager.cpp L1777](../../DetectionManager.cpp#L1777), [DetectionManager.cpp L1784](../../DetectionManager.cpp#L1784).

## THREAD-003

**Des callbacks Qt survivent à leur destinataire**

- **Description et comportement observé ou déduit.** Les destructeurs ne retirent pas les inscriptions identifiées. Les enregistrements serveur sont aussi sans le mutex utilisé pour leur parcours.
- **Fonctions concernées.** `OpenRGBDialog::~OpenRGBDialog, OpenRGBServerInfoPage::~OpenRGBServerInfoPage, LogManager::LogEntry_message` et `NetworkServer::SignalClientInfoChanged`.
- **Chemin d’exécution et déclenchement.** La fenêtre ou la page est détruite puis le producteur encore vivant signale un message de dialogue ou un changement du serveur. L’inscription utilise le pointeur brut de la vue. La file Qt ne prend effet qu’après le passage de ce pointeur à invokeMethod.
- **Attendu.** Retirer les inscriptions et synchroniser le retrait avec toute invocation en cours.
- **Conséquences utilisateur.** Appel sur un widget détruit et accumulation d’inscriptions lors de recréations.
- **Périphériques concernés.** Toutes fenêtres concernées. Le cas serveur exige une instance serveur.
- **B660-F.** Applicable indépendamment du matériel. La page serveur requiert l’usage du SDK.
- **Moteur d’effets.** Les nouveaux travailleurs ne doivent pas publier vers des abonnés déjà détruits.
- **Gravité.** P1.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Contrôler la désinscription avec un émetteur factice et vérifier le compte des abonnements pendant les cycles de vie. Utiliser des messages Qt normaux.
- **Correction proposée.** Utiliser une inscription à durée de vie définie, synchroniser registres et dispatch, et poster vers un QObject dont la durée de vie est connue.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Préserver la livraison asynchrone et l’ordre de destruction existant.
- **Tests nécessaires.** Q3, L4, L5, X1. Réouverture de la fenêtre, destruction de la page serveur et notification normale. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [OpenRGBDialog.cpp L50](../../qt/OpenRGBDialog/OpenRGBDialog.cpp#L50), [OpenRGBDialog.cpp L333](../../qt/OpenRGBDialog/OpenRGBDialog.cpp#L333), [OpenRGBDialog.cpp L511](../../qt/OpenRGBDialog/OpenRGBDialog.cpp#L511), [OpenRGBServerInfoPage.cpp L13](../../qt/OpenRGBServerInfoPage/OpenRGBServerInfoPage.cpp#L13), [OpenRGBServerInfoPage.cpp L20](../../qt/OpenRGBServerInfoPage/OpenRGBServerInfoPage.cpp#L20), [OpenRGBServerInfoPage.cpp L37](../../qt/OpenRGBServerInfoPage/OpenRGBServerInfoPage.cpp#L37), [OpenRGBServerInfoPage.cpp L112](../../qt/OpenRGBServerInfoPage/OpenRGBServerInfoPage.cpp#L112), [LogManager.cpp L117](../../LogManager.cpp#L117), [LogManager.cpp L341](../../LogManager.cpp#L341), [NetworkServer.cpp L412](../../NetworkServer.cpp#L412), [NetworkServer.cpp L861](../../NetworkServer.cpp#L861), [NetworkServer.cpp L946](../../NetworkServer.cpp#L946).

## THREAD-004

**Un callback de contrôleur peut bloquer son propre retrait**

- **Description et comportement observé ou déduit.** Le retrait réentrant reprend un mutex ordinaire détenu par le même thread. Les callbacks Qt observés passent en file et évitent ce cas précis.
- **Fonctions concernées.** `RGBController::SignalUpdate` et `UnregisterUpdateCallback`.
- **Chemin d’exécution et déclenchement.** Un callback synchrone demande sa désinscription depuis son invocation. SignalUpdate conserve UpdateMutex jusqu’à la fin de la boucle, contrairement au commentaire. UnregisterUpdateCallback tente de reprendre le même verrou.
- **Attendu.** Garantir une règle de réentrance et une fin d’abonnement sûre même lors d’une notification.
- **Conséquences utilisateur.** Blocage d’un producteur et éventuellement d’une opération appelée par Qt ou par un plugin.
- **Périphériques concernés.** Contrôleurs inscrits à des callbacks réentrants. Aucun plugin tiers exécuté.
- **B660-F.** Impact indirect, si un producteur est ajouté à ce contrôleur.
- **Moteur d’effets.** Le moteur doit pouvoir cesser de s’abonner pendant une notification de retrait.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Vérifier la réentrance avec un callback simulé et une échéance de test. Contrôler aussi le retrait depuis un autre thread.
- **Correction proposée.** Relâcher le verrou avant d’invoquer, avec durée de vie des abonnements, règles de réentrance et attente sûre hors callback.
- **Complexité.** Élevée.
- **Risque de régression.** Élevé. Le destructeur des pages repose aujourd’hui sur l’attente implicite des callbacks.
- **Tests nécessaires.** Q3, L4, R3. Auto-désinscription et arrêt depuis un autre thread. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [RGBController.cpp L1854](../../RGBController/RGBController.cpp#L1854), [RGBController.cpp L1910](../../RGBController/RGBController.cpp#L1910), [RGBController.cpp L1921](../../RGBController/RGBController.cpp#L1921), [RGBController.cpp L1941](../../RGBController/RGBController.cpp#L1941), [RGBController.cpp L1951](../../RGBController/RGBController.cpp#L1951), [RGBController.cpp L1974](../../RGBController/RGBController.cpp#L1974).

## THREAD-005

**Le travailleur peut effacer une mise à jour déposée pendant l’envoi**

- **Description et comportement observé ou déduit.** La notification Qt peut avoir lieu pour une requête qui ne déclenche aucun nouvel appel du travailleur. Des mutations par setters verrouillés peuvent être sérialisées. Leur fenêtre exacte doit être testée séparément.
- **Fonctions concernées.** `RGBController::QueueDeviceCall` et `DeviceCallThreadFunction`.
- **Chemin d’exécution et déclenchement.** Pour un contrôleur sans RESET_BEFORE_UPDATE, le travailleur lit le drapeau puis l’efface après l’appel matériel. Une nouvelle demande peut remettre le drapeau à true alors qu’il l’est encore, puis être écrasée par l’effacement final.
- **Attendu.** Coalescer les demandes anciennes sans perdre une demande déposée après la prise de la trame ou du mode en cours.
- **Conséquences utilisateur.** Dernière demande potentiellement sans effet jusqu’à la mise à jour suivante.
- **Périphériques concernés.** Contrôleurs sans RESET_BEFORE_UPDATE, selon la source de mutation et le chemin d’envoi.
- **B660-F.** À tester avec Aura USB simulé, particulièrement en activité continue.
- **Moteur d’effets.** La dernière trame d’un effet arrêté et le passage au mode suivant doivent être livrés ou explicitement annulés.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Sur un adaptateur factice, compter les appels et déposer une nouvelle demande pendant une mise à jour bloquée par une barrière sans effectuer d’I/O.
- **Correction proposée.** Consommer les générations de demandes sous verrou puis comparer la génération reçue pendant l’envoi. Préserver l’ordre mode puis couleurs.
- **Complexité.** Moyenne.
- **Risque de régression.** Élevé. Certains contrôleurs dépendent de la stratégie actuelle de coalescence.
- **Tests nécessaires.** R1, R3, L3. Vérifier dernière demande et ordre des commandes. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [RGBController.cpp L2023](../../RGBController/RGBController.cpp#L2023), [RGBController.cpp L2109](../../RGBController/RGBController.cpp#L2109), [RGBController.cpp L2128](../../RGBController/RGBController.cpp#L2128), [RGBController.cpp L2151](../../RGBController/RGBController.cpp#L2151), [RGBController.cpp L2172](../../RGBController/RGBController.cpp#L2172).

## PERF-001

**SetCustomMode publie deux mises à jour pour une seule sélection**

- **Description et comportement observé ou déduit.** Deux notifications sont émises dans le chemin local. La coalescence peut absorber un appel matériel. Le chemin réseau envoie directement à chaque appel.
- **Fonctions concernées.** `RGBController::SetCustomMode, SetActiveMode` et `UpdateMode`.
- **Chemin d’exécution et déclenchement.** Un appel à SetCustomMode trouve un mode compatible. SetActiveMode déclenche UpdateMode, suivi d’un deuxième appel explicite dans SetCustomMode.
- **Attendu.** Émettre une notification de mode et déclencher l’écriture utile, selon la sémantique du mode courant.
- **Conséquences utilisateur.** Notifications et traitements superflus. Le surcoût CPU et USB n’a pas été mesuré.
- **Périphériques concernés.** Contrôleurs qui héritent de SetCustomMode, locaux et miroirs réseau.
- **B660-F.** Applicable lorsque la B660-F est placée en mode personnalisé via cette méthode.
- **Moteur d’effets.** Éviter des transactions doublées à l’activation ou à la reprise d’un effet.
- **Gravité.** P3.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Sur un contrôleur factice, compter les notifications et les appels matériels séparément pour une sélection personnalisée.
- **Correction proposée.** Supprimer le doublon après comparaison des comportements locaux et réseau.
- **Complexité.** Faible.
- **Risque de régression.** Faible à moyen. Contrôler les chemins qui comptent sur la deuxième demande.
- **Tests nécessaires.** L3, R3, X1. Compter les notifications et commandes réseau lors du passage en Direct. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [RGBController.cpp L1457](../../RGBController/RGBController.cpp#L1457), [RGBController.cpp L1488](../../RGBController/RGBController.cpp#L1488), [RGBController.cpp L1491](../../RGBController/RGBController.cpp#L1491), [RGBController.cpp L1517](../../RGBController/RGBController.cpp#L1517), [RGBController.cpp L2072](../../RGBController/RGBController.cpp#L2072), [RGBController_Network.cpp L468](../../RGBController/RGBController_Network.cpp#L468).

## PERF-002

**Select All LEDs rafraîchit plusieurs fois la même sélection**

- **Description et comportement observé ou déduit.** Le code prévoit plusieurs parcours. Le nombre de peintures réellement exécutées dépend de la visibilité et de Qt.
- **Fonctions concernées.** `OpenRGBDevicePage::on_SelectAllLEDsButton_clicked, on_LEDBox_currentIndexChanged` et `UpdateLEDUi`.
- **Chemin d’exécution et déclenchement.** En mode par LED, une LED autre que la première entrée est sélectionnée. Le bouton change l’index, appelle explicitement le slot et demande un repaint supplémentaire. Le slot demande lui-même le repaint dans UpdateLEDUi.
- **Attendu.** Traiter la sélection une fois et laisser Qt regrouper les dessins.
- **Conséquences utilisateur.** Travail graphique redondant lors d’une action ponctuelle. Coût CPU et latence inconnus.
- **Périphériques concernés.** Toutes les vues LED en mode par LED.
- **B660-F.** Applicable en Direct, particulièrement sur un canevas peuplé.
- **Moteur d’effets.** Faible pour un moteur. Le même canevas servira cependant aux retours visuels.
- **Gravité.** P3.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Sur une vue simulée visible, instrumenter les entrées dans le slot et le paintEvent lors du passage d’une LED à toute la zone.
- **Correction proposée.** Déclencher une mise à jour unique de sélection et demander un dessin asynchrone après mise à jour de l’état.
- **Complexité.** Faible.
- **Risque de régression.** Faible. Vérifier le clic quand l’index vaut déjà zéro.
- **Tests nécessaires.** Q2, L1, L2. Vérifier le nombre de rafraîchissements et la sélection finale. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [OpenRGBDevicePage.cpp L825](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L825), [OpenRGBDevicePage.cpp L885](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L885), [OpenRGBDevicePage.cpp L2438](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L2438), [OpenRGBDevicePage.cpp L2602](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L2602), [OpenRGBDevicePage.cpp L2639](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L2639), [DeviceView.cpp L889](../../qt/DeviceView.cpp#L889), [DeviceView.cpp L946](../../qt/DeviceView.cpp#L946).

## PERF-003

**Le coût de mise à jour de la vue LED peut croître sous rendu continu**

- **Description et comportement observé ou déduit.** Le coût linéaire et les prises de verrou sont visibles dans le code. Rien n’établit un dépassement de budget ni une consommation élevée au repos.
- **Fonctions concernées.** `DeviceView::paintEvent` et `RGBController::GetColor`.
- **Chemin d’exécution et déclenchement.** Une vue reste visible pendant qu’un moteur renouvelle les couleurs. Chaque peinture parcourt les LED dessinables et acquiert AccessMutex pour chaque lecture unitaire.
- **Attendu.** Tenir une cadence de rendu et un temps GUI mesurés sur la géométrie cible, avec une lecture de couleurs cohérente.
- **Conséquences utilisateur.** Fluidité ou latence possiblement dégradée à grande géométrie et sous contention.
- **Périphériques concernés.** Toutes les vues LED alimentées par des producteurs fréquents.
- **B660-F.** Le plafond B660-F fournit une charge de simulation reproductible, avec et sans vue.
- **Moteur d’effets.** À mesurer avant de lier le rafraîchissement du canevas à la cadence de rendu.
- **Gravité.** P3.
- **Niveau de preuve.** Hypothétique.
- **Reproduction ou vérification.** Mesurer sur contrôleur factice au repos puis sous charge, vue cachée et visible, aux tailles du plan de test.
- **Correction proposée.** En cas de coût mesuré, envisager une copie cohérente par image et un plafond de fréquence d’affichage.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Vérifier les couleurs fraîchement affichées et la sélection.
- **Tests nécessaires.** L2, L6, R2, R3. Relever temps de dessin, CPU, cadence et latence. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [DeviceView.cpp L889](../../qt/DeviceView.cpp#L889), [DeviceView.cpp L946](../../qt/DeviceView.cpp#L946), [RGBController.cpp L1576](../../RGBController/RGBController.cpp#L1576), [OpenRGBDevicePage.cpp L2095](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L2095).

## PERF-004

**La page SDK cliente conserve trois QSignalMapper par actualisation**

- **Description et comportement observé ou déduit.** Les mappers restent enfants de la page après suppression des lignes. Les anciennes connexions de ces mappers vers la page restent présentes jusqu’à leur destruction. Rien n’établit des clics dupliqués.
- **Fonctions concernées.** `OpenRGBClientInfoPage::UpdateInfo` et `OpenRGBClientInfoPageResourceManagerCallback`.
- **Chemin d’exécution et déclenchement.** La page reçoit une notification de mise à jour des clients. Elle vide l’arbre puis crée trois mappers avec la page comme parent à chaque appel, y compris si l’arbre reste vide.
- **Attendu.** Réutiliser les mappers ou limiter leur durée de vie aux lignes recréées.
- **Conséquences utilisateur.** Croissance du nombre d’objets et des connexions durant une longue session SDK. Taille mémoire non mesurée.
- **Périphériques concernés.** Toute page SDK cliente qui reçoit des notifications répétées.
- **B660-F.** Conditionnel à l’usage du SDK, indépendamment du contrôleur.
- **Moteur d’effets.** Impact indirect, si l’activité d’un moteur sollicite ces notifications ou la page.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Instancier une page sans connexion réseau et provoquer des actualisations normales répétées. Compter ses enfants QSignalMapper.
- **Correction proposée.** Utiliser une connexion avec contexte pour chaque bouton ou réutiliser un seul ensemble de mappers par page.
- **Complexité.** Faible.
- **Risque de régression.** Faible à moyen. Vérifier les trois actions de chaque ligne après une reconstruction.
- **Tests nécessaires.** X1, R3. Vérifier le nombre d’objets et les clics après mises à jour successives. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [OpenRGBClientInfoPage.cpp L18](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L18), [OpenRGBClientInfoPage.cpp L51](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L51), [OpenRGBClientInfoPage.cpp L75](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L75), [OpenRGBClientInfoPage.cpp L80](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L80), [OpenRGBClientInfoPage.cpp L96](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L96), [OpenRGBClientInfoPage.cpp L100](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L100), [OpenRGBClientInfoPage.cpp L186](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L186), [OpenRGBClientInfoPage.cpp L206](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L206), [OpenRGBClientInfoPage.cpp L230](../../qt/OpenRGBClientInfoPage/OpenRGBClientInfoPage.cpp#L230).

## SDK-001

**Une description réseau rejetée peut modifier le miroir actif**

- **Description et comportement observé ou déduit.** Le client renonce au signal final en cas d’erreur, sans rétablir les groupes déjà modifiés. Le chemin d’ajout de contrôleur utilise une instance temporaire, contrairement à ce chemin.
- **Fonctions concernées.** `NetworkClient::ProcessRequest_RGBController_SignalUpdate` et `RGBController::SetDeviceDescription`.
- **Chemin d’exécution et déclenchement.** Une description ne peut pas être décodée entièrement. Pour un signal concernant un contrôleur existant, le client fournit l’objet publié au décodeur. Le décodeur modifie successivement ses groupes de champs avant de vérifier l’ensemble.
- **Attendu.** Refuser toute description incomplète sans modifier les données publiées ni les plages dépendantes.
- **Conséquences utilisateur.** Miroir et vue potentiellement incohérents après un échec de décodage.
- **Périphériques concernés.** Clients SDK qui consomment les notifications de description de contrôleur.
- **B660-F.** Impact conditionnel à l’usage réseau ou client local, indépendamment du firmware.
- **Moteur d’effets.** La topologie et l’état des effets distants doivent être validés ensemble avant publication.
- **Gravité.** P1.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Examiner défensivement la propriété de publication atomique. Vérifier en test unitaire l’invariant d’absence de mutation lorsque le décodeur interne retourne une erreur.
- **Correction proposée.** Décoder vers un état temporaire borné, vérifier les invariants et reconstruire les buffers sous verrou avant publication.
- **Complexité.** Élevée.
- **Risque de régression.** Élevé. Préserver les versions du SDK et éviter l’invalidation d’offsets.
- **Tests nécessaires.** C2, L4, X1. Valider l’état précédent conservé et les allers-retours v5 et v6. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [NetworkClient.cpp L2197](../../NetworkClient.cpp#L2197), [NetworkClient.cpp L2214](../../NetworkClient.cpp#L2214), [NetworkClient.cpp L2474](../../NetworkClient.cpp#L2474), [NetworkClient.cpp L2530](../../NetworkClient.cpp#L2530), [NetworkClient.cpp L2540](../../NetworkClient.cpp#L2540), [NetworkClient.cpp L2553](../../NetworkClient.cpp#L2553), [RGBController.cpp L3487](../../RGBController/RGBController.cpp#L3487), [RGBController.cpp L3502](../../RGBController/RGBController.cpp#L3502), [RGBController.cpp L3590](../../RGBController/RGBController.cpp#L3590), [RGBController.cpp L3612](../../RGBController/RGBController.cpp#L3612), [RGBController.cpp L3628](../../RGBController/RGBController.cpp#L3628), [RGBController.cpp L3693](../../RGBController/RGBController.cpp#L3693).

## SDK-002

**Le miroir réseau publie ses couleurs en dehors du verrou de lecture**

- **Description et comportement observé ou déduit.** Les lecteurs verrouillés peuvent voir des couleurs au milieu d’une copie ou des offsets en reconstruction. Le chemin ProcessReply_ControllerData protège son propre remplacement de vecteurs, ce qui diffère du signal étudié.
- **Fonctions concernées.** `NetworkClient::ProcessRequest_RGBController_SignalUpdate` et `RGBController::SetColorDescription, SetDeviceDescription`.
- **Chemin d’exécution et déclenchement.** Une notification de couleurs est reçue pendant la lecture du miroir par Qt. Le chemin direct de SetColorDescription écrit sans AccessMutex. Dans SetDeviceDescription, SetupColors intervient après le déverrouillage.
- **Attendu.** Publier une trame ou une géométrie cohérente sous la protection utilisée par les consommateurs.
- **Conséquences utilisateur.** Trame déchirée, état transitoire incohérent et risque mémoire en cas de reconstruction concurrente.
- **Périphériques concernés.** Tous contrôleurs miroirs SDK parcourus par une autre activité.
- **B660-F.** Si la B660-F est exposée à un client Qt, le miroir est concerné.
- **Moteur d’effets.** La vue distante et un moteur consommateur dépendent de photos cohérentes et de la génération de topologie.
- **Gravité.** P1.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Utiliser des couleurs valides dans un miroir simulé. Contrôler les lectures cohérentes lors de publications successives et de changements ordinaires de topologie.
- **Correction proposée.** Publier sous verrou exclusif, après reconstruction, ou échanger un instantané immuable validé.
- **Complexité.** Élevée.
- **Risque de régression.** Élevé. Éviter la double prise du même verrou dans le décodeur imbriqué.
- **Tests nécessaires.** L2, L4, R2, R3, X1. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [NetworkClient.cpp L2242](../../NetworkClient.cpp#L2242), [NetworkClient.cpp L2253](../../NetworkClient.cpp#L2253), [NetworkClient.cpp L2519](../../NetworkClient.cpp#L2519), [NetworkClient.cpp L2540](../../NetworkClient.cpp#L2540), [RGBController.cpp L1576](../../RGBController/RGBController.cpp#L1576), [RGBController.cpp L3688](../../RGBController/RGBController.cpp#L3688), [RGBController.cpp L3693](../../RGBController/RGBController.cpp#L3693), [RGBController.cpp L3698](../../RGBController/RGBController.cpp#L3698), [RGBController.cpp L3747](../../RGBController/RGBController.cpp#L3747).

## SDK-003

**Le déchargement d’un plugin peut chevaucher un appel SDK**

- **Description et comportement observé ou déduit.** Le code permet un chevauchement entre l’appel et l’invalidation de la cible. La manifestation dépend du plugin et du chargeur Qt.
- **Fonctions concernées.** `PluginManager::DisablePlugin, UnloadPlugin` et `OnSDKCommand`.
- **Chemin d’exécution et déclenchement.** Le serveur délègue une commande SDK pendant que Qt désactive un plugin. La vérification enabled et isLoaded est distincte de l’invocation du plugin. Le chemin de déchargement ne présente pas de synchronisation commune avec ce dispatch.
- **Attendu.** Interdire les nouveaux appels, attendre les opérations en cours, puis décharger le module et les objets publiés.
- **Conséquences utilisateur.** Plantation ou état partiel à la désactivation d’un plugin sous activité SDK.
- **Périphériques concernés.** Plugins chargés qui traitent des commandes SDK ou publient des contrôleurs.
- **B660-F.** Pas d’exposition dans la configuration cible sans ce plugin. Le serveur SDK peut rester actif indépendamment.
- **Moteur d’effets.** Les producteurs intégrés doivent eux aussi avoir un protocole d’arrêt avant libération.
- **Gravité.** P1.
- **Niveau de preuve.** Probable.
- **Reproduction ou vérification.** Évaluer le contrat avec un double de plugin et une opération ordinaire en cours. Vérifier le statut de retrait après désactivation.
- **Correction proposée.** Créer une durée de vie d’appel explicite, interdire l’entrée pendant le retrait et coordonner le retrait GUI et contrôleurs.
- **Complexité.** Élevée.
- **Risque de régression.** Élevé. Respecter l’ABI des plugins et la réentrance de leurs callbacks.
- **Tests nécessaires.** Q3, L4, R3, X1. Désactivation normale après activité SDK simulée. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [PluginManager.cpp L570](../../PluginManager.cpp#L570), [PluginManager.cpp L595](../../PluginManager.cpp#L595), [PluginManager.cpp L599](../../PluginManager.cpp#L599), [PluginManager.cpp L610](../../PluginManager.cpp#L610), [PluginManager.cpp L620](../../PluginManager.cpp#L620), [PluginManager.cpp L734](../../PluginManager.cpp#L734), [PluginManager.cpp L848](../../PluginManager.cpp#L848), [NetworkServer.cpp L1449](../../NetworkServer.cpp#L1449).

## SDK-004

**La coalescence peut faire passer des couleurs devant leur nouvelle topologie**

- **Description et comportement observé ou déduit.** Le remplacement en place peut envoyer des couleurs de nouvelle géométrie avant la description correspondante. Le décodeur de couleurs peut refuser la trame si son compte excède le miroir courant.
- **Fonctions concernées.** `NetworkServer::SendRequest_RGBController_SignalUpdate` et `NetworkClient::ProcessRequest_RGBController_SignalUpdate`.
- **Chemin d’exécution et déclenchement.** Une ancienne trame est en attente, une description de topologie arrive après elle, puis une nouvelle trame du même contrôleur remplace l’ancienne à sa position initiale.
- **Attendu.** Publier la description de la géométrie avant la première trame qui en dépend.
- **Conséquences utilisateur.** Affichage distant obsolète ou trame ignorée jusqu’à la suivante, sous pression de la file.
- **Périphériques concernés.** Serveur et client SDK avec notifications et topologie modifiable.
- **B660-F.** Conditionnel à l’usage du SDK pendant un redimensionnement B660-F.
- **Moteur d’effets.** Le mélange de générations compromet les effets continus par zone et surtout la dernière trame.
- **Gravité.** P2.
- **Niveau de preuve.** Démontré.
- **Reproduction ou vérification.** Utiliser une file de test bloquée et des messages valides comportant un redimensionnement suivi d’une trame. Vérifier l’ordre des catégories à la sortie.
- **Correction proposée.** Coalescer uniquement à l’intérieur d’une même génération et d’une même séquence de topologie.
- **Complexité.** Moyenne.
- **Risque de régression.** Moyen. Conserver une file bornée pour les clients lents.
- **Tests nécessaires.** C2, L4, R3, X1. Tester croissances et diminutions, client ralenti et déconnexion normale. [Plan de test](../TEST_PLAN.md).
- **Fichiers et lignes.** [NetworkServer.cpp L4335](../../NetworkServer.cpp#L4335), [NetworkServer.cpp L4345](../../NetworkServer.cpp#L4345), [NetworkServer.cpp L4349](../../NetworkServer.cpp#L4349), [NetworkServer.cpp L4380](../../NetworkServer.cpp#L4380), [NetworkClient.cpp L2519](../../NetworkClient.cpp#L2519), [NetworkClient.cpp L2532](../../NetworkClient.cpp#L2532), [RGBController.cpp L3736](../../RGBController/RGBController.cpp#L3736).

## Suivi de la phase 2.3

Les fiches ci-dessus décrivent l’état de l’instantané audité. Les résultats des corrections et la portée des essais figurent dans le [rapport 2.3](../PHASE_2_3_REPORT.md).

| Anomalie | État après phase 2.3 |
| --- | --- |
| [PROFILE-001](#profile-001) | Corrigée et validée en simulation |
| [PROFILE-004](#profile-004) | Corrigée et validée en simulation |
| [MODE-001](#mode-001) | Corrigée et validée en simulation |
| [UI-001](#ui-001) | Corrigée et validée en simulation |
| [UI-002](#ui-002) | Corrigée et validée en simulation |
| [THREAD-003](#thread-003) | Corrigée et validée en simulation |
| [THREAD-001](#thread-001) | En attente de décision architecturale |
| [THREAD-002](#thread-002) | En attente de décision architecturale |
| UI-003 à UI-006, ZONE-001 à ZONE-004, MODE-002 et MODE-003, PROFILE-002, PROFILE-003 et PROFILE-005 | Reportées |
| HID-001 à HID-003, THREAD-004 et THREAD-005, PERF-001 à PERF-004, SDK-001 à SDK-004 | Reportées |
