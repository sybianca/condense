# Condense 0.3.0 — écoute et mesures des quatre styles

## Écoute comparative

Chaque fichier dure six secondes. Les signaux de diagnostic sont synthétiques. Le niveau RMS global est égalisé à −26,787 dBFS après traitement. Ce réglage facilite la comparaison sans garantir une sonie identique. Les quatre styles partagent seuil −24 dB, ratio 4:1, attaque 10 ms, retour 150 ms et Mix 100 %. Auto Gain reste désactivé.

| Style | Fichiers | Point d’écoute |
|---|---|---|
| Référence | [Direct](audio/direct.wav) et [VCA](audio/VCA.wav) | Suivre les attaques des quatre bouffées de bruit dans les deux premières secondes. |
| FET | [0.2.0](audio/FET-020.wav) et [0.3.0](audio/FET-030.wav) | Comparer le premier impact et la densité de la décroissance à niveau égalisé. |
| Optical | [0.2.0](audio/Optical-020.wav) et [0.3.0](audio/Optical-030.wav) | Écouter le retour du son faible après le signal court à 2 s puis après le signal tenu qui finit à 4,65 s. |
| Vari-Mu | [0.2.0 et 0.3.0](audio/Vari-Mu.wav) | Comparer la prise progressive du signal tenu à celle du VCA. |

VCA et Vari-Mu produisent chacun exactement les mêmes échantillons entre versions sur cet extrait, avant égalisation. Leurs lois sont conservées comme références. Les deux autres styles restent des modèles de comportement. Aucune écoute subjective sur des prises musicales ni comparaison avec du matériel réel n’a été validée.

## FET

La constante d’attaque vaut désormais 0,016 + 0,20 × Attack en millisecondes. Le choix conserve une plage étendue et donne 0,056 ms au preset Parallel Room. À Attack 10 ms, la réduction atteint 99,30 % de la cible après 10 ms, contre 94,26 % auparavant, à 48 et 96 kHz. La détection et le retour du FET restent inchangés.

Le résidu non linéaire de la saturation est moyenné entre deux échantillons à partir de sa primitive. La voie directe et la composante linéaire gardent leur alignement. La moyenne modifie la phase et la réponse du résidu. Cette adaptation reprend le principe de convolution en temps continu exposé par [Parker, Zavalishin et Le Bivic, DAFx 2016](https://dafx.de/paper-archive/2016/dafxpapers/20-DAFx-16_paper_41-PN.pdf). Elle ne supprime pas tout repliement.

Avec une clé constante de 0,8 et une sinusoïde d’amplitude 0,8 à 48 kHz, la raie de repliement à 15 kHz produite par une entrée à 11 kHz passe de 0,0003056 à 0,0000483 en amplitude crête, soit −16,0 dB. En contrôle, l’harmonique à 3 kHz d’une entrée à 1 kHz varie de −0,074 dB. Ces résultats portent sur deux fréquences précises.

[Mesures FET initiales](fet-baseline.csv) · [Mesures FET finales](fet-engine.csv)

## Optical

Le détecteur RMS de 12 ms alimente une enveloppe rapide et une mémoire lente. La première suit 1,2 × Attack et 0,65 × Release. La seconde charge en 350 ms et se vide avec une constante de 6 × Release. Quand la mémoire dépasse l’enveloppe rapide, 58 % de la différence en dB s’ajoute à la réduction. Ces coefficients sont des hypothèses de conception inspirées de la [récupération optique décrite par Universal Audio](https://media.uaudio.com/assetlibrary/l/a/la-2a_manual.pdf). La mémoire reste alimentée pendant les autres styles. Les changements de style introduisent sa contribution par un fondu de 5 ms.

Réduction restante en dB après un plateau d’amplitude 0,5 suivi de silence, à 48 kHz, seuil −30 dB, ratio 4:1, Attack 10 ms, Release 150 ms. La mesure retient le maximum des dix derniers échantillons de chaque fenêtre.

| Durée du plateau | Après 100 ms, avant → après | Après 500 ms | Après 1 s |
|---|---:|---:|---:|
| 100 ms | 14,08 → 9,28 | 3,50 → 1,92 | 0,55 → 1,07 |
| 3 s | 15,92 → 13,59 | 7,06 → 6,28 | 2,07 → 3,57 |

Le début du retour est plus rapide et la fin plus lente. Sur une voix dense, vérifier en priorité que cette mémoire ne fait pas trop reculer la syllabe suivante.

[Mesures Optical initiales](optical-baseline.csv) · [Mesures Optical finales](optical-engine.csv)

## Reproduction depuis la racine du dépôt

Le correctif inverse ci-dessous s’applique uniquement au moteur 0.3.0 d’origine, extrait ici du commit d4eb1fb. Les corrections suivantes du moteur ne changent pas le rendu des styles. Pour les mesures de 0.2.0, compiler les tests fet.cpp et optical.cpp avec le même moteur temporaire et la définition −DBASELINE. Les mesures de 0.3.0 sont disponibles via les exécutables fet_test et optical_test du build CMake.

```sh
tmp=$(mktemp -d)
git archive d4eb1fb engine | tar -x -C "$tmp"
patch -R -p0 -d "$tmp" < docs/personnalite/phase2.patch
c++ -std=c++20 -O3 -I"$tmp/engine" tests/render.cpp "$tmp/engine/Engine.cpp" -o "$tmp/old"
c++ -std=c++20 -O3 -Iengine tests/render.cpp engine/Engine.cpp -o "$tmp/new"
python3 tests/listen.py "$tmp/audio" "$tmp/old" "$tmp/new"
```

Le correctif du rapport 0.2.0 requiert d’abord cette restauration pour remonter ensuite à la version 0.1.0.
