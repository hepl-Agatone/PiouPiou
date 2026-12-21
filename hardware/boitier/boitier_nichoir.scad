// Boîtier nichoir connecté – PETG/ASA
// Cotes du nichoir d'après le plan « Nichoir_V1 » : planches 20 mm, intérieur 100 x 100 mm,
// façade 270 mm, arrière 328,33 mm, toit à 22,62°, trou d'envol Ø34 centré à 190 mm du bas
// (80 mm sous le haut de la façade). Sur les 2 parois latérales : 2 TASSEAUX de 15 x 20 mm sur
// toute la profondeur, dessus à 250 mm, qui laissent 70 mm entre eux.
// => La boîte descend entre les tasseaux (69 mm de large) et s'y POSE par ses oreilles.
//    Aucune vis, aucune cale, rien à modifier : on ouvre le toit, on pose la boîte, on referme.
// - Carte retournée (composants, PIR et LED rouge vers le bas), glissée par le CÔTÉ GAUCHE dans
//   2 rainures (bords avant et arrière de la carte) jusqu'à la butée droite. Pas de fond : le PIR
//   et la LED voient le nid. Le PIR (coin avant gauche, déborde de 10 mm vers l'avant et 10 mm à
//   gauche) entre en dernier et n'a aucun rail sur son passage.
// - LiPo glissée par la gauche sur une étagère 15 mm au-dessus du dos de la carte (place des fils
//   soudés), entre 2 guides à rebord.
// - TimerCam devant la carte, couchée en travers (objectif au centre du nichoir), vissée (2 vis M2)
//   par ses 2 trous côté USB-C/Grove sur une plaque à grande fenêtre. Le Grove et l'USB-C sortent
//   par une fenêtre de la paroi droite, au-dessus du tasseau.
// Impression : boîte debout, supports (arbres) sous les oreilles, la plaque cam et les rails.
// Toutes les cotes en mm. MESURE tes pièces et corrige les valeurs ci-dessous.

/* [Pièces] */
carte   = [51, 71, 1.6];   // plaque mesurée 50 x 70 à la latte, +1 mm de marge
comp_h  = 50;              // le plus bas sous la carte : prise de la batterie (mesuré 5 cm)
pir_r   = 7;               // rayon du circuit rond du PIR SR602
pir_long = 10;             // débord du PIR au-delà du petit bord de la carte (mesuré 1 cm)
pir_lat = 10;              // débord du PIR au-delà du grand bord (1 cm, confirmé par oscar)
lipo    = [51, 36, 15];    // LiPo mesurée 50 x 35 x 15 max, +1 mm de jeu ; couchée en long : la sortie des fils (petit côté) vers le côté ouvert
cam     = [20, 45, 12];    // TimerCam X 45 x 20 x 12, objectif vers le bas
// Cam d'après le modèle 3D officiel M5Stack (M5_Hardware, U082-X) : trous à ±8 mm de l'axe,
// objectif centré à 29,5 mm des trous, entretoises Ø3,6 x 2,8 mm, vis M2.
cam_ecart = 16;            // entraxe des 2 trous de fixation (côté USB-C / Grove)
cam_trou = 3;              // distance trous -> bout USB-C (mesuré 3 mm)
cam_vis_d = 1.7;           // avant-trou pour vis M2 auto-taraudeuse
entretoise = 2.8;
cam_plein = 12;            // plaque pleine côté USB-C, le reste est une fenêtre
pl = 2;                    // épaisseur de la plaque cam
cam_sous_carte = 10;       // la cam est 10 mm plus bas que le dessous de la carte
sd = 15;                   // espace au dos de la carte pour les fils soudés (la LiPo est sur une étagère au-dessus)
ep_et = 1.5;               // épaisseur de l'étagère de la LiPo

/* [Nichoir – plan Nichoir_V1] */
nich   = [100, 100];       // intérieur (largeur, profondeur)
tass   = [15, 20];         // tasseaux latéraux (largeur, hauteur)
z_tass = 250;              // dessus des tasseaux depuis le bas du nichoir
h_av   = 270;              // hauteur de la façade
planche = 20;
toit   = 22.62;            // pente du toit (90 - 67,38)
trou_z = 190; trou_d = 34; // trou d'envol (centre, diamètre)

/* [Boîte] */
e    = 2.0;    // parois
jeu  = 1.0;    // jeu autour de la cam
gj   = 0.5;    // jeu des glissières
hr   = 4;      // hauteur des rails sous la carte (la carte repose sur 2 mm à l'avant et à l'arrière)
jeu_n = 0.5;   // jeu boîte / tasseaux de chaque côté
eo   = 4;      // épaisseur des oreilles posées sur les tasseaux
baisse = 2;    // les oreilles sont 2 mm plus haut que la plaque cam : la boîte descend de 2 mm (place sous le toit)
marge_toit = 2;
miroir = false; // true : cam et PIR passent de l'autre côté

$fn = 48;
t   = tan(toit);
ext = [nich.x - 2*tass.x - 2*jeu_n, e + cam.x + 2*jeu + carte.y + 2*gj + e];   // 69 x 98
z_b  = comp_h;                         // dessous de la carte (bas de la boîte = composant le plus bas)
zp   = z_b - cam_sous_carte;           // dessus de la plaque cam
z_o  = zp - pl;                        // dessous des oreilles = dessus des tasseaux
z_e  = z_o + baisse;                   // dessous des oreilles
dz   = z_tass - z_e;                   // repère boîte -> nichoir (hauteur)
zh   = z_b + carte.z + gj;             // dessous des barres qui retiennent la carte
zl   = z_b + carte.z + sd;             // dessus de l'étagère = dessous de la LiPo
zlt  = zl + lipo.z + gj;               // dessous des rebords de la LiPo
ztop = zlt + 1.5;
bl   = e + pir_lat + 1;                // bord gauche de la carte
br   = bl + carte.x;                   // bord droit
yb   = e + cam.x + 2*jeu;              // bord avant de la carte
yr   = yb + carte.y + gj;              // arrière de la zone carte
pir_x1 = bl - pir_lat + 2*pir_r;       // bout droit du PIR
cx0  = ext.x - e - jeu - cam.y;        // bout gauche de la cam (USB-C à droite)
camy = e + jeu;                        // avant de la cam
trou_x = cx0 + cam.y - cam_trou;
obj_x  = trou_x - 29.5;                // axe de l'objectif
ly1 = yr - 3 - gj; ly0 = ly1 - lipo.y; // LiPo contre le guide arrière
lx0 = ext.x - e - 2 - gj - lipo.x;     // LiPo poussée contre sa butée droite, fils côté gauche (ouvert)
yav = yb - pir_long - 1;               // profondeur du poteau et de l'oreille avant gauche
assert(cx0 >= pir_x1 + 2, "La cam touche le PIR");
assert(ztop <= toit_z(ly0 - 2) + marge_toit - 1, "La LiPo touche le toit");
assert(dz > trou_z + trou_d/2, "Les composants descendent devant le trou d'envol");

function toit_z(y) = h_av + planche*t + (y + (nich.y - ext.y)/2)*t - dz - marge_toit;  // sous le toit, repère boîte

module boite() {
  difference() {
    union() {
      translate([ext.x - e, 0, z_o]) cube([e, ext.y, ztop - z_o]);         // paroi droite (rien sous la plaque cam : composants à l'air)
      translate([0, ext.y - e, z_o]) cube([ext.x, e, ztop - z_o]);         // paroi arrière
      translate([0, 0, z_o]) cube([ext.x, e, ztop - z_o]);                 // façade (dès la plaque cam : rien dans le champ)
      translate([0, 0, z_o]) cube([e, yav, ztop - z_o]);                   // poteau avant gauche
      translate([0, 0, zlt]) cube([e, ext.y, ztop - zlt]);                 // poutre haute côté gauche (ouvert dessous)
      // rails sous la carte : avant après le PIR, arrière sur toute la largeur
      translate([pir_x1 + 2, yb, z_b - hr]) cube([ext.x - pir_x1 - 2, 2, hr]);
      translate([0, yr - 3, z_b - hr]) cube([ext.x, ext.y - yr + 3, hr]);
      translate([pir_x1 + 2, yb, zh]) cube([ext.x - pir_x1 - 2, 2, 6]);    // barre qui retient la carte à l'avant
      translate([pir_x1 + 1, 0, zh]) cube([2, yb + 2, 6]);                  // la relie à la façade
      translate([0, yr - 3, zh]) cube([ext.x, ext.y - yr + 3, ztop - zh]);  // retenue arrière + guide LiPo
      for (y = [yb, yr - 3]) translate([br + gj, y, z_b - hr]) cube([2, y == yb ? 2 : 3, zh - z_b + hr]);  // butées droites
      // guides LiPo
      translate([0, ly0 - 2, zl - ep_et]) cube([ext.x, 2, ztop - zl + ep_et]);
      difference() {   // étagère de la LiPo (fenêtre au milieu pour les fils)
        translate([0, ly0 - 2, zl - ep_et]) cube([ext.x, yr - ly0 + 2, ep_et]);
        translate([lx0 + 5, ly0 + 5, zl - ep_et - 1]) cube([lipo.x - 10, lipo.y - 10, ep_et + 2]);
      }
      translate([0, ly0, zlt]) cube([ext.x, 1.5, 1.5]);
      translate([0, ly1 - 1.5 + gj, zlt]) cube([ext.x, 1.5, 1.5]);
      for (y = [ly0, ly1 - 2 + gj]) translate([lx0 + lipo.x + gj, y, zl]) cube([2, 2, zlt - zl]);   // butées LiPo
      // plaque cam + voile jusqu'au rail avant
      translate([pir_x1 + 3, e - 0.01, z_o]) cube([ext.x - pir_x1 - 3, yb - e + 0.01, pl]);
      translate([pir_x1 + 3, yb, z_o]) cube([ext.x - pir_x1 - 3, 2, z_b - hr - z_o]);
      for (s = [-1, 1]) translate([trou_x, camy + cam.x/2 + s*cam_ecart/2, zp]) cylinder(d = 3.6, h = entretoise);
      // oreilles posées sur les tasseaux
      translate([ext.x - 0.01, 0, z_e]) cube([tass.x, ext.y, eo]);                 // droite, pleine longueur
      translate([-tass.x, 0, z_e]) cube([tass.x + e, yav, eo]);                    // gauche avant
      translate([-tass.x, yr - 3, z_e]) cube([tass.x + e, ext.y - yr + 3, eo]);    // gauche arrière
    }
    // fenêtre sous l'objectif et la nappe
    translate([cx0 + 1, camy + 1, z_o - 1]) cube([cam.y - cam_plein - 1, cam.x - 2, pl + 2]);
    // vis de la cam
    for (s = [-1, 1]) translate([trou_x, camy + cam.x/2 + s*cam_ecart/2, z_o - 1]) cylinder(d = cam_vis_d, h = pl + entretoise + 2);
    // fenêtre dans la paroi droite : prise Grove + USB-C
    translate([ext.x - e - 1, camy, zp + entretoise - 1]) cube([e + 2, cam.x, cam.z + 6]);
    // sous le toit incliné
    translate([-tass.x - 1, 0, 0]) rotate([90, 0, 90]) linear_extrude(ext.x + 2*tass.x + 2)
      polygon([[-1, toit_z(-1)], [ext.y + 1, toit_z(ext.y + 1)], [ext.y + 1, 300], [-1, 300]]);
  }
}
if (miroir) translate([ext.x, 0, 0]) mirror([1, 0, 0]) boite(); else boite();
echo(str("Boîte : ", ext.x, " x ", ext.y, " x ", ztop, " mm (", ext.x + 2*tass.x, " avec oreilles) ; bas à ",
         dz, " mm du fond du nichoir (haut du trou d'envol : ", trou_z + trou_d/2,
         ") ; carte à ", dz + z_b, " ; objectif à x = ", obj_x + tass.x + jeu_n, " / ", nich.x));
