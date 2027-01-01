# Reprise Claude — Condense 0.3.1

Le travail de phase 2 est intégré dans le dépôt. Aucune dépendance aux fichiers temporaires. Vérifier git status avant toute intervention.

- Lire docs/personnalite/README.md pour les mesures, les WAV et la restauration du moteur 0.2.0 sur copie. Les sources principales sont engine/Engine.cpp et Engine.h. Les deux tests ajoutés sont tests/fet.cpp et tests/optical.cpp.
- VCA et Vari-Mu restent les références. FET accélère la prise et traite le résidu de saturation par primitive. Optical sépare les relâchements rapide et lent. Aucun changement de paramètres hôte. Les anciens projets peuvent sonner différemment.
- Les bundles arm64 signés localement sont dans build/0.3.1. La 0.3.1 corrige les échantillons invalides, Auto Gain et les presets, sans changer le rendu des styles. Versions antérieures conservées. Aucune installation. Les identifiants sont communs, charger une version à la fois.
- Compilation depuis la racine selon README.md avec les dépendances du dépôt voisin Confine. Sept tests CTest réussis, dont le rendu AU hors bac à sable et le chargement CLAP. VST3 validé par pluginval niveau 5. Le niveau 10 échoue, comme en 0.3.0, sur la restauration des valeurs intermédiaires des boutons. clap-validator compte 32 succès, 11 tests ignorés et un avertissement connu sur les états invalides.
- Suite recommandée après écoute de l’utilisateur — tester des prises de voix réelles et des transitoires de batterie, contrôler le retour après tenue et les changements de style automatisés. Mesurer un balayage spectral plus large avant de généraliser la réduction de repliement. Conserver les identifiants des paramètres et le bypass à gain unitaire. Aucune validation musicale ou matérielle revendiquée.
