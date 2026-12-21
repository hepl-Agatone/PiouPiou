# Imprimer le boîtier du nichoir

## Fichier à imprimer
`boitier_nichoir_a_imprimer.stl` : une seule pièce, déjà couchée sur sa face arrière (99 × 84 × 98 mm de haut).

## Logiciel à installer (gratuit, un seul)
- **Bambu Lab** : Bambu Studio
- **Prusa** ou toute autre imprimante (Creality, Anycubic, Elegoo…) : PrusaSlicer
- **Cura** : marche aussi, si c'est celui du fablab.

## Étapes
1. Installe le slicer et, au premier lancement, choisis ton modèle d'imprimante dans l'assistant.
2. Fichier > Importer et sélectionne `boitier_nichoir_a_imprimer.stl`. Garde l'orientation : la grande paroi pleine est contre le plateau.
3. Réglages :
   - Filament : PETG (du PLA suffit pour un essai, mais il ramollit au soleil)
   - Hauteur de couche : 0,2 mm
   - Périmètres / parois : 3
   - Remplissage : 20 %
   - Supports : activés, type arbre, « sur le plateau uniquement »
   - Adhérence : bordure (brim) de 5 mm
   - Ventilation des ponts : 100 %
4. Lance le découpage (Slice) et regarde l'aperçu couche par couche : pas de pièce volante en l'air.
5. Exporte et envoie à l'imprimante :
   - Bambu : bouton « Imprimer » (Wi-Fi) ou fichier `.3mf` sur la carte SD
   - Les autres : fichier `.gcode` sur la carte SD ou la clé USB
6. Durée : environ 4 à 6 h, et environ 60 g de filament.

## Après l'impression
- Retire les supports. Glisse la carte et la LiPo par le côté gauche ; si ça force, ponce les rails.
- La cam se visse avec 2 vis M2 auto-taraudeuses de 4 à 6 mm.
- Avant tout ça, mesure l'écart entre les tasseaux du nichoir : le modèle compte 70 mm.
