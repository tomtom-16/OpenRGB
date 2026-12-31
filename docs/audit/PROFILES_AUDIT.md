# Profils et configuration

Lecture des profils JSON et binaires historiques, des réglages, de la configuration de périphériques, du choix Qt et du chemin de délégation client local. [Lecture des fichiers historiques](../../ProfileManager.cpp#L227), [profil JSON](../../ProfileManager.cpp#L560), [réglages](../../SettingsManager.cpp#L343).

| Étape | Résultat |
| --- | --- |
| Écriture | Les chemins ouvrent directement la destination. Un appel de sauvegarde de profil a annoncé un succès avec une destination indisponible en simulation. [PROFILE-001](BUG_REGISTER.md#profile-001) |
| Migration | Les sources .orp et .ors peuvent être archivées après un échec de conversion ou de sauvegarde. [PROFILE-004](BUG_REGISTER.md#profile-004) |
| Décodage | L’échec syntaxique est journalisé. La validation structurelle de l’état à appliquer reste incomplète. [PROFILE-005](BUG_REGISTER.md#profile-005) |
| Association | La restauration sélectionne un contrôleur correspondant puis compare le nombre, la position et certaines caractéristiques des zones. Les flags de personnalisation assouplissent certaines comparaisons. Les couleurs sont copiées quand le nombre total correspond. Une redistribution à total constant doit faire partie des essais. [Rapprochement des contrôleurs](../../RGBController/RGBController.cpp#L4713), [comparaison des zones](../../ProfileManager.cpp#L1445), [copie des couleurs](../../ProfileManager.cpp#L1535) |
| Périphérique absent et restauration partielle | La configuration conserve des entrées locales absentes et exclut les contrôleurs distants et virtuels. Le chargement du profil conserve son nom actif sans agréger le résultat pour chaque périphérique. [Filtrage](../../ProfileManager.cpp#L938), [conservation](../../ProfileManager.cpp#L1007), [PROFILE-002](BUG_REGISTER.md#profile-002) |
| Mode et page | L’index actif est réutilisé après comparaison partielle du catalogue. L’interface ignore le retour du chargement. Certains chemins client local annoncent seulement l’envoi de la demande. [MODE-001](BUG_REGISTER.md#mode-001), [PROFILE-003](BUG_REGISTER.md#profile-003), [client local](../../ProfileManager.cpp#L469) |

La simulation C1/C2 valide la persistance des tailles B660-F, la distinction du zéro configuré, les couleurs des zones voisines et la redistribution du budget commun. La compatibilité avec des fichiers historiques d’utilisateurs reste à qualifier. Les opérations de lecture et de sauvegarde qui parcourent la liste de contrôleurs doivent aussi participer au protocole de durée de vie. [Matrice de test](../TEST_PLAN.md#matrice-de-non-régression), [THREAD-001](BUG_REGISTER.md#thread-001), [THREAD-002](BUG_REGISTER.md#thread-002).
