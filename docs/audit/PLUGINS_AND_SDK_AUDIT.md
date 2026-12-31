# Plugins et SDK

Lecture des mises à jour de modes et couleurs, des notifications SDK, de la mise à jour des miroirs, de la découverte et du retrait des contrôleurs et du dispatch de plugins. La simulation existante valide des allers-retours de descriptions v5 et v6 en mémoire. Les sessions réseau réelles et extensions tierces restent hors validation d’exécution. [Client](../../NetworkClient.cpp#L2197), [serveur](../../NetworkServer.cpp#L4182), [gestionnaire de plugins](../../PluginManager.cpp#L734).

| Frontière | Constat |
| --- | --- |
| Commande de mode | Le serveur modifie directement le mode actif. Les règles de passage à un mode global exclusif diffèrent de l’interface. [MODE-002](BUG_REGISTER.md#mode-002) |
| Notification de mode | En v6 et au-delà, le miroir attend la notification du serveur. Les versions antérieures signalent localement le changement. Qt ignore une reconstruction de sélection lorsque ModeUpdatePending est actif. Une validation interopérabilité doit vérifier la provenance et l’ordre des événements concurrents. [Miroir réseau](../../RGBController/RGBController_Network.cpp#L468), [page Qt](../../qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp#L2105) |
| Données incomplètes | Certaines tailles externes et bornes individuelles sont vérifiées. Le décodeur d’une notification n’a pas de transaction autour de l’objet publié. [SDK-001](BUG_REGISTER.md#sdk-001) |
| Couleurs et topologie | Les copies du miroir n’acquièrent pas toujours le verrou utilisé par les lecteurs. Une trame coalescée peut dépasser l’événement de topologie qui la précède logiquement. [SDK-002](BUG_REGISTER.md#sdk-002), [SDK-004](BUG_REGISTER.md#sdk-004) |
| Désactivation plugin | Le chargement, la liste des contrôleurs publiés et l’entrée SDK partagent des objets dont la durée de vie n’est pas attachée aux appels en cours dans le chemin audité. [SDK-003](BUG_REGISTER.md#sdk-003) |

Le retrait d’un client passe par un mécanisme de teardown différé qui republie la liste. Une recette future doit vérifier la disparition des pages distantes, l’état de la dernière trame, les clients lents et la reprise d’une session. Il manque une exécution orchestrée de ces cas. [Teardown client](../../ResourceManager.cpp#L673), [R3 et X1](../TEST_PLAN.md#matrice-de-non-régression).

L’arbitrage à spécifier avant le moteur d’effets couvre l’écriture manuelle, les profils, les commandes SDK, les plugins et l’arrêt à la disparition d’une zone. Chaque transition doit définir qui peut publier la prochaine trame et comment un consommateur constate sa validité. [Recommandations](FIX_RECOMMENDATIONS.md).
