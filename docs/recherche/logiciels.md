# Références de compresseurs — comparaison ciblée

Cette lecture porte sur le moteur 0.1.0, avant les [modifications de la version 0.2.0](README.md).

## Sources et licences

- **JUCE `juce::dsp::Compressor`** — [implémentation](https://github.com/juce-framework/JUCE/blob/ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a/modules/juce_dsp/widgets/juce_Compressor.cpp), [déclaration](https://github.com/juce-framework/JUCE/blob/ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a/modules/juce_dsp/widgets/juce_Compressor.h). Le dépôt local `../confine/libs/JUCE/modules/juce_dsp/widgets/` confirme l’algorithme examiné. JUCE est sous double licence **AGPLv3 ou commerciale JUCE**. Voir le [texte de licence du dépôt](https://github.com/juce-framework/JUCE/blob/master/LICENSE.md) et les fichiers locaux `LICENSE.md`/en-têtes. L’intégrer ou réutiliser son code impose d’évaluer les conditions de la licence choisie.
- **sndfilter, `compressor.c`** — [source](https://github.com/velipso/sndfilter/blob/master/src/compressor.c), [dépôt et licence](https://github.com/velipso/sndfilter). Le projet déclare **0BSD**. Le source porte `SPDX-License-Identifier: 0BSD`. Il décrit une compression stéréo avec pré-gain, seuil, ratio, knee, attaque, relâche, pré-délai, gain de sortie et mix. Cette référence est utile pour comparer des choix d’enveloppe et de courbe. Ce n’est pas une dépendance proposée.

## Différences observables face à `Engine.cpp`

| Axe | JUCE Compressor | sndfilter compressor | `condense/engine/Engine.cpp` |
|---|---|---|---|
| Détection / liaison | Filtre de ballistique à redressement de crête. Un état par canal. | Détection stéréo liée par le maximum L/R, lissage de détecteur. | `style` choisit crête ou RMS. Les clés utilisent le maximum des canaux. Entrée sidechain externe possible. |
| Courbe | Seuil en dB converti en amplitude. Ratio appliqué en gain linéaire au-dessus du seuil, donc knee dur. | Courbe avec knee réglable, ratio, pré-gain et post-gain. Release adaptative et ligne de délai. | Courbe en dB, knee souple, plafonnement de réduction (`range`) et ratio progressif pour le style 3. |
| Temps / sortie | Attaque et release alimentent le filtre de ballistique. Sortie = signal multiplié par le gain. | Enveloppe attaque/release, release adaptative multi-zone et pré-délai. Contrôle wet/dry. | Enveloppe lissée par échantillon, temps modulés selon le style. Ajout de filtres détecteur HP/LP, mix, makeup, auto-gain, bypass progressif, écoute du détecteur et coloration. |

## Lecture pratique et limites

`Engine.cpp` est plus proche d’un compresseur de produit avec modes et fonctions de confort qu’un bloc minimal type JUCE — ses éléments distinctifs sont le routage de clé, la liaison stéréo, les filtres de détection, les styles, le plafond de réduction et les transitions de paramètres/bypass. JUCE donne un point de comparaison simple pour le gain à ratio fixe et le filtre d’enveloppe. Sndfilter montre une autre architecture avec relâche adaptative et pré-délai. Ces ressemblances sont des catégories DSP usuelles, pas une preuve de dérivation.

Limites — comparaison statique des sources et de l’API, sans mesure audio, tests de réponse impulsionnelle ni écoute A/B. Les détails d’implémentation évoluent sur les branches `master`. La licence JUCE applicable dépend de la version et du mode d’utilisation. Ne pas recopier le code source dans Condense. Cette note ne constitue pas un avis juridique.

### Fichiers locaux examinés

- `../confine/libs/JUCE/modules/juce_dsp/widgets/juce_Compressor.cpp` et `.h`; `../confine/libs/JUCE/modules/juce_dsp/processors/juce_BallisticsFilter.cpp` et `.h`; `../confine/libs/JUCE/LICENSE.md`.
- `../condense/engine/Engine.cpp` (courbe `transfer`, traitement de clé/enveloppe et chaîne de sortie).
