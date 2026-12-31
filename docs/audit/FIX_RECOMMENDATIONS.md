# Corrections proposées pour validation individuelle

Les fiches du registre décrivent la correction, sa complexité et le risque propre à chaque anomalie. Les regroupements ci-dessous expriment des dépendances de validation. Toute intervention requiert la validation individuelle du propriétaire du fork. [Registre](BUG_REGISTER.md).

## Avant le transfert Windows

| Priorité à valider | Proposition | Validation proposée |
| --- | --- | --- |
| [PROFILE-001](BUG_REGISTER.md#profile-001) puis [PROFILE-004](BUG_REGISTER.md#profile-004) | Publier l’écriture après contrôle du flux et du remplacement. N’archiver les formats historiques qu’après la réussite d’une conversion lisible. | C1/C2 et X1. Simuler les erreurs d’ouverture, d’écriture et de remplacement. Garder la configuration précédente exploitable. |
| [MODE-001](BUG_REGISTER.md#mode-001), [PROFILE-002](BUG_REGISTER.md#profile-002), [PROFILE-003](BUG_REGISTER.md#profile-003) et [PROFILE-005](BUG_REGISTER.md#profile-005) | Définir la validation du profil avant mutation, résoudre le mode par identité compatible et signaler les restaurations partielles ou refusées. | C2, L3 et X1. Profils intacts, périphérique absent, catalogue réordonné et anciennes tailles. |
| [THREAD-003](BUG_REGISTER.md#thread-003) | Synchroniser les abonnements Qt au journal et au serveur avec le cycle de vie des widgets. | Q3, L4 et L5. Rejouer les notifications après recréation à l’aide d’émetteurs factices. |
| [THREAD-001](BUG_REGISTER.md#thread-001) et [THREAD-002](BUG_REGISTER.md#thread-002) | Priorité supplémentaire si la campagne prévoit profil et rescan concurrents. Protéger la durée de vie du contrôleur et publier l’état du profil en une opération cohérente. | L4, R2 et R3. Vérifier l’arrêt des trames, la cohérence des buffers, les profils sauvegardés et les callbacks après retrait. |
| [UI-001](BUG_REGISTER.md#ui-001) et [UI-002](BUG_REGISTER.md#ui-002) | Corriger l’éligibilité de la suppression et conserver Annuler actif. | Q2 et C1. Vérifier le drapeau de personnalisation et l’intégrité après annulation. |

## Pendant et après qualification matérielle

- Vérifier les transitions normales de la carte en H2 et distinguer l’état logiciel de la sortie observée. Le scénario de transport en échec se joue en simulation avant de choisir la propagation des statuts et le réessai. [MODE-003](BUG_REGISTER.md#mode-003), [H2](../TEST_PLAN.md#matrice-de-non-régression).
- Planifier une qualification séparée des lectures de version des périphériques Aura autres que la carte mère, puis des bornes et couleurs des contrôleurs de topologie différente. [HID-001](BUG_REGISTER.md#hid-001), [ZONE-001](BUG_REGISTER.md#zone-001), [ZONE-002](BUG_REGISTER.md#zone-002), [ZONE-003](BUG_REGISTER.md#zone-003), [ZONE-004](BUG_REGISTER.md#zone-004).
- Traiter le chemin SDK et le déchargement de plugins avant un usage concurrent ou en réseau. Conserver la compatibilité des versions déjà prises en charge. [MODE-002](BUG_REGISTER.md#mode-002), [SDK-001](BUG_REGISTER.md#sdk-001), [SDK-002](BUG_REGISTER.md#sdk-002), [SDK-003](BUG_REGISTER.md#sdk-003), [SDK-004](BUG_REGISTER.md#sdk-004).

## Avant le moteur d’effets

Définir l’autorité d’écriture par zone et le cas des modes exclusifs globaux. Donner à chaque trame une identité de topologie et une plage de couleurs logique. Sérialiser la configuration et le passage de mode avant publication de la première trame. Le retrait d’un contrôleur doit couper les producteurs et fermer les abonnements pendant que les objets sont encore vivants. Associer cette conception aux scénarios R2 et R3 avant toute implémentation. [Modes et topologie](ZONES_AND_MODES_AUDIT.md), [durée de vie](THREADING_AUDIT.md), [plan de test](../TEST_PLAN.md#matrice-de-non-régression).

Les petits défauts d’interaction UI-003 à UI-006 suivent leurs cas de recette individuels. HID-002 demande une vérification d’ordre d’initialisation et d’arrêt avant refonte. HID-003 et PERF-004 peuvent être traités à part. Les sujets PERF-001 à PERF-003 attendent des mesures avant une décision d’optimisation. [Audit GUI](UI_AUDIT.md), [contrôleurs](CONTROLLERS_AUDIT.md), [mesures proposées](PERFORMANCE_AUDIT.md).

## Suite donnée en phase 2.3

- PROFILE-001 et PROFILE-004 utilisent le remplacement atomique de Qt et la vérification de la conversion avant archivage. Les demandes de sauvegarde déléguées au serveur local utilisent l’accusé de réception du SDK v6. Les cas de remplacement, de profils historiques et de bouclage sont séparés dans le plan.
- MODE-001 associe les modes globaux par nom et capacités compatibles. Un index source invalide ou une identité introuvable ou ambiguë conserve le mode courant. Le chargement peut restaurer les paramètres des modes correspondants et les couleurs lorsque les tailles de tampons concordent.
- UI-001, UI-002 et THREAD-003 ont été corrigées et sont couvertes par des reproductions ciblées.
- THREAD-001 nécessite la publication d’un état cohérent par contrôleur. THREAD-002 nécessite une garantie de durée de vie pendant les opérations de profil. Ces deux changements attendent une décision du propriétaire. La [cartographie des threads, verrous et retraits](../PHASE_2_3_REPORT.md#analyse-préalable-de-la-concurrence) décrit les tests par barrières proposés. [Plan de test](../TEST_PLAN.md#phase-23--robustesse).
