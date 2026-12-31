# Multithreading et durée de vie

Les chemins examinés relient les événements Qt, le travailleur du contrôleur, la détection, les notifications des gestionnaires, les profils et le SDK. La vérification a porté sur les verrous effectivement acquis, le moment de publication des pointeurs et les chemins d’arrêt. La compilation instrumentée ciblée utilise ASan et UBSan. La validation dynamique des races reste à faire. [Méthode](AUDIT_SUMMARY.md#outils-et-résultats), [travailleur de contrôleur](../../RGBController/RGBController.cpp#L2101).

| Frontière | Constat |
| --- | --- |
| Profil vers travailleur et canevas | Les écritures directes des tableaux contournent les setters protégés. Le travailleur acquiert AccessMutex en lecture pendant ses appels. [THREAD-001](BUG_REGISTER.md#thread-001) |
| Détection vers lecteurs de liste | La liste est reconstruite sous verrou. Le profil recopie une référence non protégée et conserve des pointeurs bruts. [THREAD-002](BUG_REGISTER.md#thread-002) |
| Callbacks vers l’interface | Les appels Qt examinés sont mis en file. L’émetteur doit encore posséder une destination vivante au moment de poster. La fenêtre principale et la page serveur laissent des inscriptions actives. [THREAD-003](BUG_REGISTER.md#thread-003) |
| Callbacks vers le contrôleur | Les rappels sont invoqués sous UpdateMutex. Le retrait reprend le verrou si le callback retire sa propre inscription. [THREAD-004](BUG_REGISTER.md#thread-004) |
| Demande vers transport | Les drapeaux séparés ordonnent les mises à jour prises ensemble. L’effacement tardif peut absorber une demande plus récente. [THREAD-005](BUG_REGISTER.md#thread-005) |
| SDK et plugin vers producteur | Les publications de miroirs et le déchargement de plugins comportent des protections différentes selon le chemin. [SDK-002](BUG_REGISTER.md#sdk-002), [SDK-003](BUG_REGISTER.md#sdk-003) |

UpdateLEDs et UpdateMode passent par le travailleur local. UpdateZoneLEDs, UpdateZoneMode et SaveMode peuvent acquérir les verrous et appeler l’adaptateur immédiatement. La page Qt utilise le chemin par zone lors d’une sélection de mode par LED. Un délai bloquant peut donc se retrouver sur le thread GUI pour un périphérique compatible. Aucun temps de blocage n’a été mesuré. [Appels directs](../../RGBController/RGBController.cpp#L2050), [appel Qt](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L1385).

Pour les essais R2 et R3, contrôler ensemble les invariants de topologie, l’arrêt des producteurs et le moment de la libération. Un arrêt sain doit aussi couvrir une file qui contient encore une trame, un callback Qt déjà posté et un ancien profil restauré. [Plan de test](../TEST_PLAN.md#matrice-de-non-régression).
