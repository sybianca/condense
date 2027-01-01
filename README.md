# Condense 0.3.1

[Comparaisons FET et Optical, mesures et WAV](docs/personnalite/README.md) · [Reprise Claude](REPRISE_CLAUDE.md)

[Recherche, changements et mesures comparatives](docs/recherche/README.md) · [Spécification actualisée](docs/SPEC.md)

Compresseur mono et stéréo à liaison stéréo intégrale, sans latence ajoutée. Version de travail pour macOS Apple Silicon.

![Éditeur natif](docs/ui/native.png)

## Prise en main

Choisir **Drum Glue** sur une batterie. Descendre le seuil directement dans le graphe, puis ajuster Attack et Release. La trace orange mesure la réduction avant compensation et mélange. **Freeze** fige l’historique et laisse le traitement actif. Le double-clic rétablit la valeur initiale d’un potentiomètre.

Les quatre styles conservent les réglages au changement. **VCA** et **FET** suivent les crêtes. **Optical** et **Vari-Mu** utilisent une moyenne quadratique. Optical garde une mémoire des passages soutenus. FET et Vari-Mu ajoutent une légère saturation dépendante de la réduction.

**Mix** mélange en amplitude les voies directe et traitée. Auto Gain estime une correction plafonnée à 12 dB, établie en une seconde environ puis lissée lentement. Il la maintient durant les silences et les arrêts de lecture. Makeup ajuste la voie traitée, Output règle le mélange. Bypass revient au direct en 5 ms et reste actif au changement de preset. La mention « edited » signale un preset retouché. Le choisir à nouveau dans le menu rétablit ses valeurs.

Pour **Kick Duck**, router un signal vers le bus auxiliaire dans la station audio. L’indicateur de bus reflète son activation par l’hôte. Un bus activé peut rester silencieux. Les filtres HP et LP travaillent uniquement sur la détection. Maintenir Listen pour écouter le détecteur. L’écoute est momentanée et exclue de la sauvegarde.

## Binaires et installation manuelle

Les bundles 0.3.1 sont dans `build/0.3.1/`. Les bundles 0.3.0 sont dans `build/0.3.0/`. Les bundles 0.2.0 sont dans `build/0.2.0/`. Les versions 0.1.0 restent dans `build/Condense_artefacts/Release/`. Les identifiants sont communs. Charger une seule version à la fois. Copier le format souhaité dans le dossier utilisateur correspondant, puis relancer la détection dans la station audio.

| Bundle | Destination |
| --- | --- |
| VST3/Condense.vst3 | ~/Library/Audio/Plug-Ins/VST3/ |
| AU/Condense.component | ~/Library/Audio/Plug-Ins/Components/ |
| CLAP/Condense.clap | ~/Library/Audio/Plug-Ins/CLAP/ |

Signature locale ad hoc. Les binaires ne sont pas notariés. Aucune installation automatique.

## Compilation

CMake 3.22+, compilateur C++20, Ninja et outils de développement macOS. Par défaut, la compilation utilise les dépendances du dépôt voisin Confine. Le dossier indiqué par `CONFINE_LIBS` doit contenir JUCE et clap-juce-extensions avec ses sous-modules.

```sh
cmake -S . -B build-local -G Ninja -DCMAKE_BUILD_TYPE=Release -DCONFINE_LIBS="$PWD/../confine/libs"
cmake --build build-local --parallel 6
ctest --test-dir build-local --output-on-failure
```

Le test AU requiert l’accès au service AudioComponent de macOS. Pour compiler uniquement le moteur et ses tests, utiliser `-DCONDENSE_PLUGIN=OFF`.

## Vérifications

- Tests du moteur à 44,1, 48, 96 et 192 kHz, comparaison des blocs de 1 et 2 048 échantillons, transfert, liaison stéréo, parallèle, bypass, détection, gain automatique et reprise après un échantillon invalide.
- Test du processeur JUCE, restauration d’état, side-chain mono sur piste stéréo, cadence des mesures et création de l’éditeur.
- Chargement et traitement de blocs par les binaires AU et CLAP. VST3 validé avec pluginval aux niveaux 5 et 10.
- clap-validator a compté 32 réussites, 11 tests ignorés, aucun échec et un avertissement. L’adaptateur signale un succès pour un état aléatoire invalide. Le processeur ignore les données dépourvues de XML Condense valide.

La calibration des quatre styles et de la compensation reste à évaluer à l’écoute. La validation sur chaque station audio et la notarisation restent ouvertes.

## Références

[Spécification](docs/SPEC.md) · [Brief](CONDENSE_PROMPT.md) · [Maquette HTML simulée](docs/ui/mockup.html)

Dépendances utilisées pour cette compilation

- JUCE 9.0.7, révision `ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a`, régime AGPL comme Confine.
- clap-juce-extensions, révision `cacbc07d54a86f35c2c4430ab37cdb57b6b746da`, MIT.
- IBM Plex Sans, [licence OFL](ui/fonts/OFL.txt).
