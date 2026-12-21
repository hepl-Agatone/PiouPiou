# Boîtier du nichoir connecté

Boîtier imprimé en 3D (PETG) qui se pose sur les 2 tasseaux du nichoir (plan Nichoir_V1), sans vis ni modification du nichoir.

- `boitier_nichoir.scad` : modèle paramétrique OpenSCAD (toutes les cotes en tête de fichier)
- `boitier_boite.stl` : la pièce dans le repère du modèle
- `impression/boitier_nichoir_a_imprimer.stl` : la même, déjà couchée sur sa face arrière, prête pour le slicer
- `impression/A_LIRE_impression.md` : logiciel, réglages et étapes d'impression
- `apercu_*.png` : rendus du boîtier
- `vue3d/index.html` : vue 3D interactive (ouvrir dans un navigateur)

Contenu : carte retournée (composants, PIR et LED vers le nid) glissée par le côté gauche dans 2 rainures ;
LiPo sur une étagère 15 mm au-dessus de la carte, fils vers le côté ouvert ; TimerCam en travers devant la carte,
objectif au centre, vissée M2 sur une plaque à fenêtre. Avant d'imprimer : mesurer l'écart entre les tasseaux (70 mm prévu).
