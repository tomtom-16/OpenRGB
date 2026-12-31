# OpenRGB — consignes du fork

## Périmètre et validation

La phase 1 est un audit documentaire de l'instantané `a162efbd79b7cf56871ff06a8508844921ed0bf5`. Toute modification fonctionnelle requiert la validation explicite du propriétaire du fork. La [feuille de route](docs/ROADMAP.md) définit les étapes proposées après validation.

La cible matérielle est l'ASUS ROG STRIX B660-F GAMING WIFI sous Windows 11 x64, dans une configuration sans Armoury Crate ni plugin OpenRGB Effects. Le développement se fait sous macOS. Maintenir les chemins macOS, Windows et Linux ainsi que le comportement des autres périphériques, du CLI, du SDK et des profils existants.

## Travail dans le dépôt

- Suivre le C++17, Qt Widgets et qmake du [projet](OpenRGB.pro#L10), ainsi que le style décrit dans [CONTRIBUTING.md](CONTRIBUTING.md#L22). Garder les changements ciblés.
- Citer les sources et séparer les constats de code, les observations sur matériel et les hypothèses. Associer tout correctif à un cas du [plan de test](docs/TEST_PLAN.md).
- Conserver la [GPLv2](LICENSE#L1), les mentions de copyright et les licences des dépendances. Vérifier la compatibilité des contributions et dépendances avant toute redistribution.
- Réutiliser les chemins HID du dépôt. Exclure les modifications de firmware et les essais de commandes matérielles inconnues. Respecter les limites documentées par ASUS et commencer les essais physiques avec un montage de taille et de consommation connues.
- Pour chaque modification de topologie, vérifier la cohérence des index, la validité des buffers et l'arrêt des producteurs de trames avant la destruction du contrôleur. Vérifier la sauvegarde et le rechargement, y compris les configurations antérieures.
