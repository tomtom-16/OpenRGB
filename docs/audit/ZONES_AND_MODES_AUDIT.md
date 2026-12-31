# Zones, LED et modes

Le parcours couvre les accesseurs de zones et de couleurs, la reconstruction des buffers, les segments et cartes matricielles, les adaptateurs Aura USB et un contre-exemple MSI, la page Qt, les modes globaux et de zone, et les transitions venant des profils et du SDK. [Socle des contrôleurs](../../RGBController/RGBController.cpp#L2259), [Aura USB](../../Controllers/AsusAuraUSBController/AsusAuraUSBController/RGBController_AsusAuraUSB.cpp#L216), [MSI 185](../../Controllers/MSIMotherboardController/MSIMotherboard185Controller/RGBController_MSIMotherboard185.cpp#L168).

| Invariant | Résultat |
| --- | --- |
| Taille et capacité | Le plafond partagé traite un cas Aura précis. Le chemin générique vérifie moins de contraintes. [ZONE-001](BUG_REGISTER.md#zone-001) |
| Nombre physique et valeurs de couleurs | Certaines zones MSI utilisent une seule valeur pour plusieurs LED. Les accès unitaires et la construction du tampon ne partagent pas la limite effective. [ZONE-002](BUG_REGISTER.md#zone-002) |
| Offsets et zones voisines | La reconstruction générique conserve les valeurs aux offsets globaux, tandis qu’Aura USB remappe les couleurs par zone. [ZONE-003](BUG_REGISTER.md#zone-003) |
| Segments et cartes | Le canevas corrigé en phase 2.1 reconstruit sa géométrie et borne les indices. Le chemin JSON et la synchronisation des tailles dans les groupes ont des vérifications propres. [L6](../TEST_PLAN.md#phase-21--vue-graphique-des-led), [ZONE-004](BUG_REGISTER.md#zone-004), [UI-003](BUG_REGISTER.md#ui-003) |

Le banc cible couvre les tailles zéro, les transitions successives, la redistribution entre en-têtes et les limites de paquets Direct jusqu’à 500 LED simulées. Le futur moteur devra associer une trame à une géométrie et une plage logique précises. [C1, C2, R1 et R2](../TEST_PLAN.md#matrice-de-non-régression), [THREAD-001](BUG_REGISTER.md#thread-001), [SDK-004](BUG_REGISTER.md#sdk-004).

## Transitions de modes

- Qt passe par des setters et actualise l’éligibilité de la vue LED. Un mode exclusif global demande la remise des zones en héritage. Le serveur SDK peut affecter le mode directement. Le profil réutilise l’index quand la taille du catalogue correspond et peut restaurer seulement une partie des paramètres. [SetActiveMode](../../RGBController/RGBController.cpp#L1457), [MODE-001](BUG_REGISTER.md#mode-001), [MODE-002](BUG_REGISTER.md#mode-002).
- Aura USB sélectionne le mode matériel des zones peuplées. Le résultat de l’écriture de l’effet n’est pas propagé jusqu’à l’état logique après détection. La simulation existante couvre les échecs d’initialisation. La transition en cours de session après une erreur de transport reste à vérifier. [MODE-003](BUG_REGISTER.md#mode-003), [D1 et H2](../TEST_PLAN.md#matrice-de-non-régression).
- La file locale prend un instantané des deux drapeaux et exécute la demande de mode avant les LED si les deux sont présentes. Un drapeau peut être effacé après la soumission d’une nouvelle demande. La publication des paramètres de profil et de la trame doit être synchronisée séparément. [THREAD-005](BUG_REGISTER.md#thread-005), [THREAD-001](BUG_REGISTER.md#thread-001).
