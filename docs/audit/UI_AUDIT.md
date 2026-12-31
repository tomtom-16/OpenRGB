# Interface Qt

Lecture détaillée de la fenêtre principale et de ses onglets, de la page périphérique, de la vue LED et de l’éditeur de zone. Lecture ciblée des éditeurs périphérique et matrice, du choix et de l’éditeur de profil, des pages serveur et client SDK et de la console. Recherche de motifs dans les pages de réglages et de plugins. [Fenêtre](../../qt/OpenRGBDialog/OpenRGBDialog.cpp#L511), [page périphérique](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L445), [éditeur de zone](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L163).

| Comportement | Constat |
| --- | --- |
| Retrait dans une liste vide | Le bouton reste actif et son clic marque la configuration. Confirmé en simulation. [UI-001](BUG_REGISTER.md#ui-001) |
| Validation des segments | L’invalidation du conteneur désactive aussi Annuler. Confirmé hors écran. Les champs et curseurs des segments groupés peuvent diverger. [UI-002](BUG_REGISTER.md#ui-002), [UI-003](BUG_REGISTER.md#ui-003) |
| Sauvegarde sur le périphérique | L’activation regarde le mode sélectionné de la zone. Le clic vérifie le mode global actif. [UI-004](BUG_REGISTER.md#ui-004) |
| Couleur modifiée ailleurs | La notification rafraîchit le canevas visible sans relire les champs de la sélection. [UI-005](BUG_REGISTER.md#ui-005) |
| Choix du profil | Le ComboBox ne restaure pas systématiquement le choix effectif après un échec. [PROFILE-003](BUG_REGISTER.md#profile-003) |
| Connexion SDK | Le champ de port et le clic ne partagent pas de règle de validation. [UI-006](BUG_REGISTER.md#ui-006) |

Le banc existant couvre Edit Zone, les modes vides, la fermeture d’éditeurs pendant le remplacement des pages et les transitions de visibilité de la vue LED. Les notifications Qt examinées passent en file. Les callbacks de journal et d’état du serveur restent enregistrés après destruction de leurs vues. La page cliente conserve ses mappers lors des reconstructions. [Cas Q1 à Q3](../TEST_PLAN.md#matrice-de-non-régression), [cas L1 à L6](../TEST_PLAN.md#phase-21--vue-graphique-des-led), [THREAD-003](BUG_REGISTER.md#thread-003), [PERF-004](BUG_REGISTER.md#perf-004).

Les paires de blocage et réactivation de signaux lues dans les éditeurs de zone, de périphérique et de profil sont appariées dans les chemins examinés. L’écart d’état dans l’éditeur de zone provient du parcours différent des lignes dans les deux sens de synchronisation. Les dialogues secondaires, les traductions, le clavier et l’intégration au bureau ont été examinés par sondage. [Blocage de signaux](../../qt/OpenRGBZoneEditorDialog/OpenRGBZoneEditorDialog.cpp#L60), [ZONE-004](BUG_REGISTER.md#zone-004).
