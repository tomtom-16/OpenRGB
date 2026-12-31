# Performance et activité au repos

| Observation de code | Mesure requise |
| --- | --- |
| SetCustomMode appelle deux fois la mise à jour. Le travailleur peut en fusionner une partie. Le miroir SDK transmet chaque appel directement. [PERF-001](BUG_REGISTER.md#perf-001) | Compter séparément notifications, commandes réseau et écritures de transport simulées. |
| Select All LEDs actualise la sélection par le signal Qt et par un appel direct, puis demande un dessin supplémentaire. [PERF-002](BUG_REGISTER.md#perf-002) | Compter les appels du slot et les peintures exécutées sur un canevas visible. |
| La peinture lit les couleurs une par une sous verrou. Le coût sous rendu continu est une hypothèse. [PERF-003](BUG_REGISTER.md#perf-003) | Mesurer CPU, temps de peinture, contention et cadence, vue visible et masquée, puis au repos. |
| La page cliente reconstruit son arbre et alloue trois mappers à chaque actualisation, même sans ligne. [PERF-004](BUG_REGISTER.md#perf-004) | Mesurer le nombre d’objets enfants et la mémoire sur une longue séquence de notifications simulées. |

Le travailleur local dort sur une variable de condition jusqu’à l’arrivée d’une mise à jour. Le report de couleur Qt emploie un temporisateur mono-coup de délai nul avec contexte et un drapeau qui évite d’en placer plusieurs à la fois sur une page. Les notifications réseau de couleurs sont coalescées par contrôleur. La géométrie et l’ordre de ces notifications exigent une vérification séparée. [Attente du travailleur](../../RGBController/RGBController.cpp#L2109), [temporisateur Qt](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L1940), [SDK-004](BUG_REGISTER.md#sdk-004).

Le banc valide des nombres de rapports Direct attendus en mémoire. Aucun profilage CPU, mémoire, GUI ou USB, aucune mesure de latence, aucune cadence de veille et aucune consommation anormale au repos n’ont été établis pendant cette phase. Le scénario R3 est le point d’entrée pour ces mesures. [R1 et R3](../TEST_PLAN.md#matrice-de-non-régression).
