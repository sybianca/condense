# Condense 0.2.0 — trois corrections mesurées

La version 0.2.0 modifie le calcul de la réduction Vari-Mu, les deux filtres du détecteur et la compensation de gain. À réglages identiques, les sessions qui utilisent ces fonctions peuvent changer de niveau. Conserver un rendu de référence avant de remplacer la 0.1.0.

## Ce que les références permettent de conclure

- [Publications sur la compression et le gain automatique](architectures.md). L’architecture feed-forward et le lissage de la réduction en dB restent adaptés. Le VCA atteint 63,21 % de sa cible en une constante de temps sur un échelon. Ce résultat valide la convention temporelle choisie.
- [Manuels des quatre familles de matériel](machines.md). Les temps de retour et les circuits dépendent des appareils. Nous conservons les commandes communes et les coefficients de couleur actuels. Aucune mesure sur matériel ne justifie de les recalibrer pour le moment.
- [Comparaison de JUCE et sndfilter](logiciels.md). Ces lectures éclairent le choix du détecteur lié et du traitement sans anticipation. Aucun code de ces compresseurs n’a été repris.

## Courbe Vari-Mu

Sur la version précédente, multiplier un genou large par un ratio dépendant du niveau pouvait produire une pente de sortie négative. Avec Threshold à −36 dB, Ratio à 20:1 et Knee à 24 dB, un incrément d’entrée de 0,01 dB pouvait diminuer la sortie de 0,05553 dB.

Dans la nouvelle courbe, la pente de la réduction passe linéairement de zéro à 1 − 1/R entre Threshold − Knee/2 et Threshold + 12 dB. Son intégrale donne la réduction en dB. Le ratio affiché est le ratio **local** atteint à la fin de la transition, avant plafonnement par Range. C’est une décision de conception propre à Condense. Même à Knee nul, la progression du Vari-Mu subsiste.

Le balayage de −60 à 0 dB par pas de 0,01 dB couvre quatre styles, quatre ratios et trois largeurs de genou. Aucune inversion de la courbe statique n’a été mesurée en 0.2.0. Ce test exclut la saturation et la réponse temporelle.

## Filtres de détection

Deux étages du premier ordre en cascade plaçaient la coupure près de −6 dB, avec un décalage selon la fréquence d’échantillonnage. Chaque filtre est maintenant un biquad Butterworth du second ordre, Q = 1/√2, selon les équations LPF et HPF de l’[Audio EQ Cookbook de Robert Bristow-Johnson](https://www.w3.org/TR/audio-eq-cookbook/). Le choix de −3 dB à la fréquence affichée est une convention de conception. La fréquence interne est bornée à 49 % de la fréquence d’échantillonnage.

Mesure en mode Listen sur la seconde moitié d’une sinusoïde d’une seconde, en dB.

| Échantillonnage | HP 100 Hz avant | LP 8 kHz avant | Après, pour les deux |
|---|---:|---:|---:|
| 44,1 kHz | −6,14 | −5,13 | −3,01 |
| 48 kHz | −6,13 | −5,26 | −3,01 |
| 96 kHz | −6,08 | −5,82 | −3,01 |
| 192 kHz | −6,05 | −5,97 | −3,01 |

## Auto Gain

Le facteur fixe de 48 % de la réduction moyenne sous-compensait les signaux testés. La nouvelle estimation compare l’énergie du programme à celle du même signal atténué, avant coloration, Makeup et Mix. Les deux puissances et la correction en dB suivent des moyennes exponentielles de constante 2 s. Le plafond reste à +12 dB. L’estimateur se fige sous −70 dBFS ou en bypass.

Ce choix s’inspire de la comparaison entrée/sortie étudiée par [Giannoulis, Massberg et Reiss, section 3.3](https://joshreiss.github.io/documents/2013/Giannoulis%20Massberg%20Reiss%20-%20dynamic%20range%20compression%20automation%20-%20JAES%202013.pdf). Le calcul de Condense utilise des puissances non pondérées. Il ne garantit ni égalité de sonie perçue ni protection des crêtes.

À 48 kHz, une sinusoïde de 220 Hz décroît exponentiellement et redémarre toutes les 500 ms pendant 16 s. Mesure RMS sortie moins entrée sur les quatre dernières secondes, seuil −22 dB, ratio 4:1, Mix 100 %, autres paramètres par défaut.

| Style | 0.1.0 | 0.2.0 |
|---|---:|---:|
| VCA | −4,697 dB | −0,011 dB |
| FET | −6,792 dB | −0,087 dB |
| Optical | −3,176 dB | −0,013 dB |
| Vari-Mu | −3,363 dB | −0,015 dB |

Sur Vari-Mu, deux changements contribuent à la différence. Sur un plateau VCA d’amplitude 0,5 après 12 s, l’écart passe de −4,68 à −0,025 dB. Une seconde de silence ne fait pas dériver la correction. Sur une entrée constante pilotée par une clé externe pulsée à 90 Hz, la profondeur crête à creux vaut 13,381 dB sans compensation et 13,382 dB avec compensation en 0.2.0.

## Reproduction et suite

[Mesures initiales](before.csv) · [Mesures finales](after.csv) · [Différence des moteurs](engine.patch) · [Banc de mesure](../../tests/characterize.cpp)

Après compilation, exécuter `build-local/characterize` depuis la racine. Pour reconstruire la référence 0.1.0 dans une copie temporaire, depuis la même racine sur macOS ou Linux avec un compilateur C++20, utiliser les commandes suivantes.

```sh
tmp=$(mktemp -d)
cp -R engine "$tmp/"
patch -R -p0 -d "$tmp" < docs/recherche/engine.patch
c++ -O3 -std=c++20 -DBASELINE -I"$tmp/engine" tests/characterize.cpp "$tmp/engine/Engine.cpp" -o "$tmp/before"
"$tmp/before"
```

Les cinq suites CTest passent. Le VST3 passe pluginval niveau 5. CLAP compte 32 succès, 11 tests ignorés et un avertissement de chargement d’état aléatoire, déjà présent en 0.1.0.

Pour l’écoute, imprimer deux rendus de chaque extrait avec les deux versions successives. Garder la même entrée et laisser au moins 12 s de prélecture pour Auto Gain. Sur une voix, comparer la fin des syllabes et des notes tenues en Optical. Sur une batterie, comparer les attaques FET à Mix 25 %. Sur un bus stéréo, comparer la cohésion du Vari-Mu à 1–2 dB de réduction. Faire une passe à niveau égalisé manuellement puis une passe avec Auto Gain seul. Relever les crêtes, les écarts de niveau et les préférences à l’aveugle avant de modifier les constantes temporelles ou la saturation.
