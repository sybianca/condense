# Repères d’architecture — `Engine.cpp`

Cette lecture porte sur le moteur 0.1.0, avant les [modifications de la version 0.2.0](README.md).

## Sources primaires

- Giannoulis, Massberg et Reiss, « Digital Dynamic Range Compressor Design—A Tutorial and Analysis », *JAES* 60(6), 2012, p. 399–408. [PDF auteur (QMUL)](https://www.eecs.qmul.ac.uk/~josh/documents/2012/GiannoulisMassbergReiss-dynamicrangecompression-JAES2012.pdf) · [notice AES](https://aes.org/publications/elibrary-page/?id=16354). Voir §1 (commandes, p. 399–400), §2 (détection et constantes temporelles, p. 401–403), §3 (architectures, p. 403–405), §4–5 (comparaison et recommandations, p. 405–408). Les auteurs insistent sur le choix entre feed-forward/feedback, peak/RMS, domaine linéaire/log et sur l’absence d’un schéma universel. Ils recommandent le feed-forward pour stabilité et prévisibilité.
- Giannoulis, Massberg et Reiss, « Parameter Automation in a Dynamic Range Compressor », *JAES* 61(10), 2013, p. 716–726. [PDF auteur (QMUL)](https://joshreiss.github.io/documents/2013/Giannoulis%20Massberg%20Reiss%20-%20dynamic%20range%20compression%20automation%20-%20JAES%202013.pdf). Voir §1.2 (modèle feed-forward et contrôles, p. 717), §2.4 (auto make-up, p. 721), §3 (évaluation, p. 721–724). L’article propose deux voies de compensation — estimation via réduction moyenne (avec estimation de référence) ou comparaison de loudness entrée/sortie, et rapporte leurs résultats d’écoute/mesure.

## Comparaison au moteur

- **Chaîne principale** — `Engine.cpp:97–124` est un détecteur feed-forward — clé interne ou sidechain externe, filtrage optionnel, détection de niveau, courbe statique, puis lissage attack/release de la réduction. Le signal audio reçoit ensuite le gain. C’est cohérent avec le modèle général feed-forward décrit en 2012–2013. Ce n’est pas une reproduction d’un algorithme précis de l’article — les variantes `style` ajoutent leurs propres constantes, mémoire et coloration (`:71`, `:110–129`).
- **Détection** — le code calcule un peak commun et une puissance lissée à 12 ms. Styles 0–1 emploient le peak, styles 2–3 la racine RMS (`:107–109`). La clé est le maximum absolu des canaux (`:97–108`), donc pas de détecteur RMS indépendant par canal. Le tutoriel 2012 traite peak et RMS comme choix de conception. Il ne permet pas de qualifier ici le « meilleur » style sans essai d’écoute et mesure sur le contenu cible.
- **Courbe statique** — seuil, ratio, knee et limite de réduction sont appliqués par `transfer` (`:32–48`). Le knee est quadratique dans sa zone. Le style 3 fait varier le ratio avec le dépassement. Cela suit les paramètres usuels (2012, §1) tout en étant une réalisation propre au moteur.
- **Compensation automatique** — `autoDb_` suit `0,48 × GR`, borné à 12 dB, avec une constante de 2 s (`:81`, `:122–124`). Le temps de 2 s est du même ordre que le lissage discuté en 2013, §2.2–2.4, mais la règle du code ne mesure ni loudness entrée/sortie ni le terme de référence `c_Est` de la méthode moyenne. C’est donc une compensation heuristique liée à la GR instantanée lissée, pas l’auto make-up loudness-based de l’article. L’équivalence de loudness n’est pas garantie, notamment sur du contenu transitoire.

## Limites de comparaison

Les articles analysent des architectures et des méthodes particulières, pas ce code ni ses « styles ». Les pages indiquées sont celles de la revue (le PDF auteur peut avoir une pagination de fichier différente). Cette lecture est statique — aucun rendu audio, test de performance ou test perceptif n’a été effectué. Elle ne conclut donc ni sur la qualité sonore ni sur la stabilité de toutes les conditions d’exécution.
