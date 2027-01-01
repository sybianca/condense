# CONDENSE — spécification sonore

## Intention et périmètre

Compresseur large bande mono/stéréo, quatre styles commutables, détection simple et chaîne latérale filtrable. La priorité est le réglage rapide et lisible : seuil, ratio, attaque et retour restent au premier plan. Les styles partagent la façade et les commandes. Changer de style ne charge pas de preset et ne modifie aucune valeur affichée. Lire les rapports [0.2.0](recherche/README.md) et [0.3.0](personnalite/README.md).

## Schéma de signal

```text
Internal / External → HP → LP → détecteur → commande de réduction
                                                   ↓
Entrée ─┬─→ voie traitée → réduction → Auto Gain → Makeup ─┐
        └─→ voie directe alignée ───────────────────────────┴→ Mix → Output → sortie
```

La chaîne latérale n’altère que le détecteur, jamais l’audio traité. HP et LP sont indépendants, désactivables, à pente fixe de 12 dB/octave. Mix aligne les chemins et interpole linéairement en amplitude: 0 % = direct, 100 % = traité, 50 % entre deux copies identiques conserve leur niveau. GR affiché est la réduction de la voie traitée avant compensation et mélange. Le bypass restitue l’entrée à gain unitaire, y compris si Output est modifié. La latence reste constante et la transition est lissée sans clic. À l’activation, Listen s’arrête. GR appliqué est affiché à 0 dB.

## Paramètres

| Commande | Plage et unité | Initiale | Loi / comportement |
|---|---:|---:|---|
| Threshold | −60 à 0 dB | −18 dB | Seuil de référence. Le trait horizontal du graphe est déplaçable et bidirectionnellement lié. |
| Ratio | 1:1 à 20:1 | 4:1 | Pente au-dessus du seuil. La courbe compacte expose ratio et knee. En Vari-Mu, rapport local à 12 dB au-dessus du seuil, avant Range. |
| Attack | 0,02 à 100 ms | 10 ms | Temps affiché en ms. Temps caractéristique vers la cible, modulé par le style. |
| Release | 20 à 2 000 ms | 150 ms | Temps affiché en ms. Temps nominal, modulé par le style et le signal. |
| Knee | 0 à 24 dB | 6 dB | Largeur de transition douce autour du seuil. |
| Range | 0 à 60 dB | 60 dB | Plafond de réduction. 0 dB désactive la compression. |
| Mix | 0 à 100 % | 100 % | Mélange direct/traité linéaire en amplitude. |
| Auto Gain | Arrêt / marche | Arrêt | Rapport des énergies directe et atténuée, avant coloration et Makeup. Double lissage dont la fenêtre s’élargit jusqu’à 2 s, plafond de 12 dB. L’estimation continue quand Auto Gain est coupé ou en bypass, et repart des nouveaux réglages s’ils changent pendant ce temps. Elle est conservée à l’arrêt de la lecture. Ajout affiché avant Mix. Gel pendant silences, sans effacer le ducking ni les variations musicales. |
| Makeup | −18 à +18 dB | 0 dB | Gain manuel de la voie traitée, après compensation Auto Gain. |
| Output | −18 à +18 dB | 0 dB | Gain final après mélange. Exclu du bypass. |
| Side Chain source | Internal / External | Internal | En External, absence de bus signalée explicitement. Aucune substitution automatique. État « connecté, silencieux » séparé si l’hôte le fournit. |
| HP | Arrêt / marche, 20 à 2 000 Hz | Arrêt | Passe-haut du détecteur uniquement. |
| LP | Arrêt / marche, 1 000 à 20 000 Hz | Arrêt | Passe-bas du détecteur uniquement. |
| Stereo Link | 0 à 100 % | 100 % | Liaison par défaut pour garder le centre. Les canaux partagent le gain selon le lien choisi. |
| Listen | momentané | Arrêt | Écoute le signal de détection après filtrage. Coupé immédiatement au bypass. |

## Styles

Les styles restent distinguables à réduction GR comparable, y compris sans saturation. Les valeurs d’Attack/Release restent visibles en unités réelles et ne deviennent jamais inertes. Chaque style applique les mêmes réglages utilisateur à sa propre loi de détection et d’enveloppe.

| Style | Détection et transfert | Temps et caractère |
|---|---|---|
| **VCA** (défaut) | Détection de crête avec lissage réglable. Coude symétrique, ratio sélectionné directement. | Attack et Release pilotent fidèlement les temps nominaux. Faible coloration. Référence précise pour lier un bus à 2–3 dB de GR en gardant l’impact. |
| **FET** | Détection de crête rapide. Transfert plus ferme, ratio affiché appliqué directement. | Constante d’attaque en ms égale à 0,016 + 0,20 × Attack. Lissage du résidu de saturation par primitive. Release raccourci et nerveux, avec modulation croissante par GR. Saturation harmonique douce augmente avec la réduction. Pour écraser une room, puis la mélanger à 25 %. |
| **Optical** | Détection lissée de type moyenne. Courbe progressive, ratio affiché conservé. | Prise arrondie. Retour rapide à 0,65 × Release et mémoire lente à 6 × Release, chargée en 350 ms. Aucun étage de saturation dédié. Stabilise la voix sans rogner les consonnes. |
| **Vari-Mu** | Détection moyenne. Entrée douce. Le ratio local augmente progressivement de 1:1 à Threshold − Knee/2 jusqu’à la valeur affichée à Threshold + 12 dB, avant application de Range. | Attack/Release règlent les temps de l’enveloppe avec prise progressive et retour souple. Coloration harmonique légère croissant avec GR. Pour cohésion de bus à 1–2 dB sans effacer le relief. |

Knee élargit ou resserre la transition propre à chaque transfert. Range plafonne la GR effective de tous les styles. Modifier Attack/Release influe sur leur enveloppe sans remplacer les indications nominales. Aucune commande ne change d’échelle ou de valeur au changement de style. Le changement de style doit rester audible à GR proche, et ces écarts sont à valider à l’écoute.

## Interface et retour visuel

Fenêtre d’environ 1 000 px, barre supérieure de 48 px avec nom à gauche et presets centrés. Base graphite, IBM Plex Sans, chiffres tabulaires, graduations fines et potentiomètres sobres. Bleu pour le signal, orange pour la réduction, même apparence pour les quatre styles. Les styles sont visibles en permanence. Threshold/Ratio/Attack/Release occupent le premier plan. Knee/Range sont secondaires.

Le panneau central trace quelques secondes d’historique sur un axe temps commun: enveloppe de détection bleue et GR orange descendant depuis 0 dB sur sa propre échelle. En mode externe, nomme la source de pilotage. Une courbe de transfert compacte et les mesures In, GR, Out en dB restent lisibles. À Mix 25 %, GR représente toujours la compression entière de la voie traitée. Le volet Side Chain est compact. Son résumé fermé montre source et filtres actifs. Bypass est libellé en toutes lettres, en haut à droite, avec état textuel et contraste. La maquette signale discrètement que ses signaux sont simulés.

## Scènes et épreuves d’écoute

- **Drum Glue** (ouverture): VCA, −18 dB, 4:1, 10 ms, 150 ms, knee 6 dB, range 60 dB, mix 100 %, GR visible d’environ 2–3 dB.
- **Parallel Room**: FET, −24 dB, 8:1, 0,2 ms, 80 ms, knee 3 dB, range 24 dB, mix 25 %.
- **Vocal Level**: Optical, −22 dB, 3:1, 12 ms, 250 ms, knee 9 dB, range 10 dB, mix 100 %.
- **Mix Bus**: Vari-Mu, −16 dB, 2:1, 30 ms, 400 ms, knee 12 dB, range 6 dB, mix 100 %.
- **Kick Duck**: VCA, source External, −24 dB, 4:1, 2 ms, 120 ms, knee 3 dB, range 12 dB, mix 100 %. Offre une simulation de déconnexion du bus, clairement distincte d’un bus connecté silencieux.

Protocole: jouer une boucle fixe de batterie, abaisser Threshold jusqu’au corps voulu, conserver le claquant de caisse claire avec Attack, puis régler Release juste avant le coup suivant. Figer l’historique et comparer les styles au même passage et à GR comparable. Tester le HP pour réduire l’influence du grave sur un bus, puis Kick Duck avec un kick externe. Comparer bypass à niveau perçu proche. Auto Gain peut servir à approcher cette égalité, mais ne doit pas masquer le ducking. Écouter Mix à 0, 25 et 100 % et contrôler que le retour d’enveloppe reste visible à 25 %.

## Hypothèses à valider à l’oreille

1. Les constantes de temps et la quantité de saturation proposées donnent des identités distinctes sans modélisation exhaustive. Ajuster notamment le FET et le retour en deux temps Optical.
2. Pour Vari-Mu, la progression jusqu’à 12 dB au-dessus du seuil reste musicale et la valeur affichée est compréhensible.
3. L’estimateur Auto Gain reste stable pendant les silences, corrige assez la perte moyenne sans compenser les accents ni le ducking.
4. La pente fixe de 12 dB/octave suffit aux usages de side-chain, et le comportement de la liaison stéréo préserve le centre.
5. Le bypass à gain unitaire est la comparaison la plus claire lorsque Output ou Makeup sont différents. Son niveau perçu sera donc à contrôler séparément au protocole d’écoute.
