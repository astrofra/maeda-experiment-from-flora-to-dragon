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
