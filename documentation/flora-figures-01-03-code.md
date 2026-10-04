# Flora — code des Béziers et de l’easing, figures 01 et 03

Ces extraits correspondent aux figures de la planche générée par
[`tools/plot-flora-analysis.py`](../tools/plot-flora-analysis.py).
Les blocs Java reproduisent la décompilation **CFR 0.152** conservée dans
`source/cfr/` ; les blocs Python reprennent les fonctions de la planche.
Le Java décompilé est une reconstruction du bytecode archivé, pas le fichier
source original écrit par John Maeda.

## Figure 01 — construire un pétale avec quatre Béziers cubiques

### Java décompilé : `cal2panel.petal2()`

Source : [`source/cfr/cal2panel.java`](../source/cfr/cal2panel.java),
lignes 122–133. La méthode définit les points de contrôle, enchaîne les quatre
courbes et demande le remplissage du contour à `Ctm`.

```java
public void petal2(Graphics gv, float loarm, float arma, float armb, float rot, int x, int y, float hiarm, int hiy) {
    float ax = (float)x - (float)((double)arma * Math.cos(rot));
    float ay = (float)y - (float)((double)arma * Math.sin(rot));
    float bx = (float)x + (float)((double)armb * Math.cos(rot));
    float by = (float)y + (float)((double)armb * Math.sin(rot));
    this.ai.moveto(0.0f, 0.0f);
    this.ai.curveto(loarm, 0.0f, ax, ay, x, y);
    this.ai.curveto(bx, by, hiarm, hiy, 0.0f, hiy);
    this.ai.curveto(-hiarm, hiy, -bx, by, -x, y);
    this.ai.curveto(-ax, ay, -loarm, 0.0f, 0.0f, 0.0f);
    this.ai.fill(gv);
}
```

Les lettres de la figure correspondent aux arguments suivants :

| Figure | Java | Rôle |
| --- | --- | --- |
| `a` | `loarm` | Longueur de la poignée horizontale à l’origine |
| `b`, `c` | `arma`, `armb` | Longueurs des deux poignées autour du point `(e, f)` |
| `d` | `rot` | Angle de ces poignées, en radians |
| `e`, `f` | `x`, `y` | Coordonnées du point de jonction à droite |
| `g` | `hiarm` | Longueur de la poignée horizontale au point `(0, h)` |
| `h` | `hiy` | Ordonnée de l’extrémité sur l’axe de symétrie |

Les deux points de contrôle qui entourent la jonction sont donc :

```text
A = (e − b cos(d), f − b sin(d))
B = (e + c cos(d), f + c sin(d))
```

Chaque appel `curveto(P1, P2, P3)` utilise le point courant comme départ `P0`.
La courbe cubique correspondante s’écrit, pour `0 ≤ u ≤ 1` :

```text
C(u) = (1−u)³ P0 + 3(1−u)²u P1 + 3(1−u)u² P2 + u³ P3
```

Ici, `u` parcourt une courbe dans l’espace ; il ne représente pas le temps de
l’animation. Les deux dernières courbes complètent le contour par symétrie
`x → −x`.

### Python utilisé dans la planche

Les fonctions `petal2()` et `draw_curve()` ci-dessous sont extraites du
[programme Python](../tools/plot-flora-analysis.py), avec leurs imports et
la structure `Preset` nécessaires à leur utilisation.

```python
import math
from dataclasses import dataclass

import numpy as np

F = np.float32


@dataclass
class Preset:
    values: np.ndarray
    rgb: tuple[int, int, int]


def petal2(preset: Preset) -> np.ndarray:
    """cal2panel.petal2(): the four cubic control polygons, in drawing order."""
    loarm, arma, armb, rot, x, y, hiarm, hiy = preset.values
    cosine, sine = math.cos(float(rot)), math.sin(float(rot))
    ax, ay = F(x - F(float(arma) * cosine)), F(y - F(float(arma) * sine))
    bx, by = F(x + F(float(armb) * cosine)), F(y + F(float(armb) * sine))
    return np.array([
        [(0, 0), (loarm, 0), (ax, ay), (x, y)],
        [(x, y), (bx, by), (hiarm, hiy), (0, hiy)],
        [(0, hiy), (-hiarm, hiy), (-bx, by), (-x, y)],
        [(-x, y), (-ax, ay), (-loarm, 0), (0, 0)],
    ], dtype=np.float32)


def draw_curve(ax, curve, **kwargs):
    from matplotlib.path import Path as MplPath
    from matplotlib.patches import PathPatch
    patch = PathPatch(MplPath(curve, [MplPath.MOVETO] + [MplPath.CURVE4] * 3),
                      fill=False, **kwargs)
    ax.add_patch(patch)
```

La figure 01 utilise la **configuration 2**. Ses paramètres viennent du deuxième
appel `addval()` de `doinits()`, ligne 205 de `cal2panel.java` :

```java
this.addval(35.3553f, 76.0592f, 94.6256f, 2.52134f, 111, 202, 80.1561f, 320, new Color(104, 41, 94));
```

`petal2()` renvoie les quatre ensembles `(P0, P1, P2, P3)` ; `draw_curve()` les
trace avec les chemins cubiques de Matplotlib. La figure 01 montre ainsi la
géométrie continue des courbes. Le moteur Java [`Ctm`](../source/cfr/Ctm.java)
les approxime ensuite par des segments pour dessiner l’applet ; cette
discrétisation est étudiée séparément dans la figure 09.

### Où la Bézier est-elle réellement calculée ? `Ctm.curveto()` et `BCurve()`

`curveto()` est une méthode de la classe **`Ctm` fournie avec l’applet**,
conservée dans [`archive/classes/Ctm.class`](../archive/classes/Ctm.class).
`cal2panel` crée son instance avec `Ctm ai = new Ctm();` (ligne 15).
Cette méthode appartient donc au code livré avec l’œuvre, et non au framework
Java standard. L’archive établit cette provenance ; elle ne permet pas, à elle
seule, d’attribuer personnellement chaque routine à Maeda.

Le premier extrait, `petal2()`, construit les points de contrôle. Le calcul
des points intermédiaires du contour se trouve dans **`BCurve()`**, appelée
par `curveto()` :

```text
cal2panel.petal2()          définit les quatre courbes du pétale
  → Ctm.curveto()          transforme leurs contrôles en coordonnées de dessin
    → Ctm.BCurve()         subdivise chaque Bézier et ajoute des points
  → Ctm.fill()
    → Graphics.fillPolygon()  Java AWT remplit le polygone obtenu
```

#### Préparation des coordonnées : `curveto()`

Extrait de [`source/cfr/Ctm.java`](../source/cfr/Ctm.java), lignes 214–223 :

```java
public void curveto(float p2x, float p2y, float p3x, float p3y, float p4x, float p4y) {
    int a = this.x(p2x, p2y);
    int b = this.y(p2x, p2y);
    int c = this.x(p3x, p3y);
    int d = this.y(p3x, p3y);
    int e = this.x(p4x, p4y);
    int f = this.y(p4x, p4y);
    this.BCurve(this.penx << 16, this.peny << 16, a << 16, b << 16, c << 16, d << 16, e << 16, f << 16);
    this.addpt(e, f);
}
```

`penx` et `peny` contiennent le point de départ. `p2`, `p3` et `p4`
désignent les deux contrôles et l’arrivée. Les méthodes `x()` et `y()`
appliquent la matrice de transformation puis la conversion entière
`(int)(valeur + 0.5f)`. Les décalages `<< 16` convertissent ces coordonnées
en nombres à virgule fixe **16.16**, utilisés pour les subdivisions.

#### Calcul de la courbe : `BCurve()`

Extrait intégral de [`source/cfr/Ctm.java`](../source/cfr/Ctm.java),
lignes 249–277. La longue expression qui calcule les coordonnées `y` est
conservée telle que CFR la restitue.

```java
public void BCurve(int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4) {
    int y34;
    int y234;
    int y23;
    int y12;
    int y123;
    int y1234;
    int dy;
    int x12 = x1 + x2 >> 1;
    int x23 = x2 + x3 >> 1;
    int x123 = x12 + x23 >> 1;
    int x34 = x3 + x4 >> 1;
    int x234 = x23 + x34 >> 1;
    int x1234 = x123 + x234 >> 1;
    int dx = (x1 < x1234 ? x1234 - x1 : x1 - x1234) >> 16;
    if (dx + (dy = (y1 < (y1234 = (y123 = (y12 = y1 + y2 >> 1) + (y23 = y2 + y3 >> 1) >> 1) + (y234 = y23 + (y34 = y3 + y4 >> 1) >> 1) >> 1) ? y1234 - y1 : y1 - y1234) >> 16) > 10) {
        this.BCurve(x1, y1, x12, y12, x123, y123, x1234, y1234);
    }
    int newx = x1234 + this.ONEHALF >> 16;
    int newy = y1234 + this.ONEHALF >> 16;
    this.penx = newx;
    this.peny = newy;
    this.addpt(this.penx, this.peny);
    dx = (x1234 < x4 ? x4 - x1234 : x1234 - x4) >> 16;
    dy = (y1234 < y4 ? y4 - y1234 : y1234 - y4) >> 16;
    if (dx + dy > 10) {
        this.BCurve(x1234, y1234, x234, y234, x34, y34, x4, y4);
    }
}
```

Il s’agit d’une subdivision de **de Casteljau au milieu**. Pour lire le calcul,
on peut regrouper les coordonnées en points `P1` à `P4`, selon la numérotation
de cette méthode. L’écriture suivante explique la géométrie avant arrondis ;
elle ne remplace pas l’extrait Java :

```text
P12 = (P1 + P2) / 2
P23 = (P2 + P3) / 2
P34 = (P3 + P4) / 2

P123 = (P12 + P23) / 2
P234 = (P23 + P34) / 2

M = (P123 + P234) / 2       point de la Bézier au paramètre u = 1/2

Demi-courbe gauche : P1, P12, P123, M
Demi-courbe droite : M, P234, P34, P4
```

Dans le Java, `(x1 + x2) >> 1` réalise une moyenne entière. La méthode
recommence récursivement sur une demi-courbe lorsque la somme des écarts
absolus en `x` et `y`, chacun ramené à l’unité du dessin par `>> 16`, dépasse
`10`. Ce seuil mesure la distance entre une extrémité et le milieu calculé ;
il ne mesure pas une erreur de courbure. Le milieu est ajouté avec
`(coordonnée + 32768) >> 16`, puisque `ONEHALF = 32768`.

Cette lecture des calculs est également confirmée par la décompilation
[`Procyon de Ctm`](../source/procyon/Ctm.java), où les moyennes en `y`
apparaissent sur des lignes séparées.

Enfin, le remplissage passe à Java AWT dans `Ctm.fill()` (lignes 237–241) :

```java
public void fill(Graphics g) {
    this.gr = g;
    this.gr.fillPolygon(this.xpts, this.ypts, this.npts);
    this.npts = 0;
}
```

Les Béziers ont alors été converties en un polygone. Cette conversion et les
arrondis expliquent les facettes visibles sur les figures qui reproduisent le
moteur `Ctm`, notamment la figure 06. La figure 01 conserve les mêmes contrôles,
mais les dessine avec les courbes lisses de Matplotlib.

## Figure 03 — faire évoluer l’angle avec un easing cubique

### Java décompilé : `efloat.val()`

Source : [`source/cfr/efloat.java`](../source/cfr/efloat.java), lignes 39–58.
Dans cette classe, `a` est la valeur de départ, `b` la cible, `dur` la durée en
millisecondes, `t` l’instant du premier échantillon et `cx` la valeur mémorisée.
Ces noms `a` et `b` désignent ici les bornes de l’interpolation, indépendamment
des paramètres géométriques `a` et `b` du pétale.

```java
public float val() {
    if (this.t == -1L) {
        this.t = System.currentTimeMillis();
        return this.a;
    }
    long nt = System.currentTimeMillis();
    long dt = nt - this.t;
    if (dt >= this.dur) {
        this.donep = true;
        this.cx = this.b;
        return this.b;
    }
    boolean tostartp = false;
    dt = this.dur - dt;
    long top = dt * dt * dt;
    long bot = this.dur * this.dur * this.dur;
    tostartp = true;
    this.cx = tostartp ? (float)top * (this.a - this.b) / (float)bot + this.b : (float)top * (this.b - this.a) / (float)bot + this.a;
    return this.cx;
}
```

Comme `tostartp` vaut `true` au moment du calcul, la formule effectivement
utilisée est, pour un temps écoulé `τ` compris entre `0` et `D` :

```text
p(τ) = p_fin + (p_début − p_fin) × (1 − τ/D)³
progression(τ) = 1 − (1 − τ/D)³
```

C’est un easing cubique de décélération (*ease-out*) : le mouvement est rapide
au départ, puis ralentit à l’approche de la cible. À mi-durée, 87,5 % du
déplacement est accompli. Cette écriture mathématique décrit le profil ; les
arrondis `float` sont conservés dans le code ci-dessous.

### Python utilisé dans la planche

Cette fonction reprend `efloat.val()` pour un temps écoulé fourni explicitement.
Elle utilise `F = np.float32`, défini dans le premier bloc Python, afin de
conserver l’ordre des opérations et les arrondis du Java.

```python
def efloat(a, b, elapsed: int, duration: int):
    """efloat.val(): retain each float32 operation, including the order."""
    a, b = F(a), F(b)
    if elapsed == 0:
        return a
    if elapsed >= duration:
        return b
    top, bot = (duration - elapsed) ** 3, duration ** 3
    return F(F(F(top) * F(a - b)) / F(bot) + b)
```

La figure 03 applique cette fonction à l’angle `d` pendant la transition
**2 → 3**. La durée est `gdur = 2000` ms (`cal2panel.java`, ligne 42).
Les valeurs de départ et d’arrivée sont le quatrième argument des appels
`addval()` aux lignes 205 et 206 :

```text
d_début =  2.52134 rad ≈  144,46°
d_fin   = −3.84251 rad ≈ −220,16°
variation             ≈ −364,62°
```

Voici un exemple minimal de calcul des échantillons de la figure, à exécuter
après les blocs Python précédents. Les constantes sont retranscrites ici pour
la lecture ; le programme de la planche les extrait directement du Java.

```python
duration = 2000
d_start, d_end = F(2.52134), F(-3.84251)
times = np.linspace(0, duration, 401).astype(int)
angles = [
    math.degrees(float(efloat(d_start, d_end, int(t), duration)))
    for t in times
]
# Abscisses de la figure : times / 1000, en secondes.
# Ordonnées : angles, en degrés.
```

L’interpolation porte directement sur les valeurs de `d`, sans réduction modulo
`2π`. Les poignées parcourent donc plus d’un tour complet. Il s’agit de leur
angle local dans `petal2()`, distinct de la rotation globale de la fleur.
Le modèle de la planche étudie une transition complète à horloge fixée ; cet
extrait ne reproduit pas la gestion des clics qui interrompent une transition.
