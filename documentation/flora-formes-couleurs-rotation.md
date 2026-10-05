**Flora — formes, ordre des transformations, couleurs, rotation et état initial**

Analyse du 5 octobre 2026, fondée sur les décompilations CFR 0.152 et
Procyon 0.6.0 présentes dans le dépôt. Ces fichiers reconstruisent le bytecode
archivé ; ce ne sont pas les sources Java originales de John Maeda.
Les numéros de lignes ci-dessous concernent ces décompilations, pas les ports.

**1. Le changement de forme est-il codé en dur ou aléatoire ?**

**Les huit formes cibles sont codées en dur. Les formes intermédiaires sont
calculées par interpolation, sans tirage aléatoire.**

Dans `doinits()`, huit appels à `addval()` fournissent chacun huit paramètres
géométriques et une couleur. `addval()` les range dans les tableaux `as`, `bs`,
`cs`, `ds`, `es`, `fs`, `gs`, `hs` et `cols`. La capacité `maxmorphs = 14`
n’est donc pas le nombre de formes : seuls huit jeux de valeurs sont ajoutés.
Sources : [CFR, source/cfr/cal2panel.java, lignes 202–212](../source/cfr/cal2panel.java#L202)
pour les constantes, lignes [77–111](../source/cfr/cal2panel.java#L77) pour leur
stockage et ligne [28](../source/cfr/cal2panel.java#L28) pour la capacité.
Procyon confirme les huit appels dans
[source/procyon/cal2panel.java, lignes 201–211](../source/procyon/cal2panel.java#L201).

Plus précisément, le programme stocke **les paramètres qui construisent les
points de contrôle**, et non une liste complète de coordonnées pour chaque
image. Leur correspondance avec les arguments de `petal2()` est la suivante :

| Paramètre | Argument de `petal2()` | Rôle |
| --- | --- | --- |
| `a` | `loarm` | Longueur de la poignée horizontale à l’origine |
| `b`, `c` | `arma`, `armb` | Longueurs des deux poignées à la jonction droite |
| `d` | `rot` | Angle de ces deux poignées, en radians |
| `e`, `f` | `x`, `y` | Position de la jonction droite |
| `g` | `hiarm` | Longueur de la poignée horizontale à l’autre extrémité |
| `h` | `hiy` | Ordonnée de cette extrémité, située sur l’axe de symétrie |

Cette correspondance se lit dans
[source/cfr/cal2panel.java, lignes 154–162](../source/cfr/cal2panel.java#L154).
Les contrôles autour de la jonction sont calculés ainsi, puis les quatre
Béziers cubiques ferment le pétale par symétrie :

```text
A = (e − b × cos(d), f − b × sin(d))
B = (e + c × cos(d), f + c × sin(d))
```

Source : [source/cfr/cal2panel.java, lignes 122–133](../source/cfr/cal2panel.java#L122).
Les quatre appels `curveto()` relient successivement `(0, 0)`, `(e, f)`,
`(0, h)`, `(-e, f)` et de nouveau `(0, 0)`.

Lors d’un changement, `mvector()` donne les nouvelles cibles aux interpolateurs
`efloat` et `eint`. La durée configurée est **2 000 ms** ; chaque interpolateur
commence à mesurer ce délai à son premier appel `val()` après le changement.
Le profil mathématique, avant les arrondis propres aux nombres flottants et
entiers, est :

```text
p(τ) = p_cible + (p_départ − p_cible) × (1 − τ / 2000)³
pour 0 ≤ τ ≤ 2000 ms ; ensuite p = p_cible.
```

Le mouvement ralentit donc à l’approche de la cible. Sources :
[source/cfr/cal2panel.java, ligne 42](../source/cfr/cal2panel.java#L42),
lignes [63–74](../source/cfr/cal2panel.java#L63) et
[87–98](../source/cfr/cal2panel.java#L87) ;
[source/cfr/efloat.java, lignes 21–25 et 39–57](../source/cfr/efloat.java#L21) ;
[source/cfr/eint.java, lignes 17–21 et 39–57](../source/cfr/eint.java#L17).

**2. L’ordre d’enchaînement des formes est-il fixe ou aléatoire ?**

**Il est fixe et cyclique. Le passage à la forme suivante est déclenché par
le relâchement d’un bouton de souris.**

`mouseUp()` appelle `morph()`. Cette méthode incrémente `morphc`, revient à
zéro lorsqu’elle atteint `nmorphs`, puis sélectionne tous les paramètres
au même indice :

```java
public void morph() {
    ++this.morphc;
    if (this.morphc >= this.nmorphs) {
        this.morphc = 0;
    }
    this.mvector(this.as[this.morphc], this.bs[this.morphc], this.cs[this.morphc], this.ds[this.morphc], this.es[this.morphc], this.fs[this.morphc], this.gs[this.morphc], this.hs[this.morphc], this.cols[this.morphc]);
}
```

Extrait de [source/cfr/cal2panel.java, lignes 114–120](../source/cfr/cal2panel.java#L114).
Le déclenchement se trouve aux lignes [264–268](../source/cfr/cal2panel.java#L264).
Procyon donne le même comportement aux lignes
[116–122](../source/procyon/cal2panel.java#L116) et
[266–270](../source/procyon/cal2panel.java#L266) de `source/procyon/cal2panel.java`.

En numérotant les configurations de **1 à 8** pour la lecture, la séquence
est `1 → 2 → 3 → 4 → 5 → 6 → 7 → 8 → 1 → …` ; les indices Java vont de 0 à 7.
Le premier relâchement sélectionne donc la configuration 2.
`morphc`, déclaré sans initialiseur à la ligne
[30](../source/cfr/cal2panel.java#L30), commence à zéro selon l’initialisation
des champs entiers Java ; l’installation de la configuration 1 est détaillée
dans la réponse 5.

Le code ne déclenche pas automatiquement la configuration suivante à la fin
des deux secondes : `val()` conserve alors sa cible, et le seul appel à
`morph()` dans les décompilations est celui de `mouseUp()`. Des clics rapprochés
peuvent interrompre une transition : `next()` reprend la valeur mémorisée `cx`.
Ils modifient les états intermédiaires visibles, tout en conservant l’ordre
des cibles. Sources : [source/cfr/efloat.java, lignes 21–25 et 46–49](../source/cfr/efloat.java#L21),
[source/cfr/eint.java, lignes 17–21 et 46–49](../source/cfr/eint.java#L17).

**3. Les couleurs et leur ordre sont-ils fixes ou aléatoires ?**

**La palette et son ordre sont fixes. Chaque couleur est associée à une
configuration géométrique précise.**

| Configuration | Indice Java | Couleur cible dans le code | Ligne de `source/cfr/cal2panel.java` |
| --- | --- | --- | --- |
| 1, initiale | 0 | Rose, `Color.pink` | [204](../source/cfr/cal2panel.java#L204) |
| 2 | 1 | Violet, `new Color(104, 41, 94)` | [205](../source/cfr/cal2panel.java#L205) |
| 3 | 2 | Bleu, `Color.blue` | [206](../source/cfr/cal2panel.java#L206) |
| 4 | 3 | Orange, `Color.orange` | [207](../source/cfr/cal2panel.java#L207) |
| 5 | 4 | Rouge, `Color.red` | [208](../source/cfr/cal2panel.java#L208) |
| 6 | 5 | Blanc, `Color.white` | [209](../source/cfr/cal2panel.java#L209) |
| 7 | 6 | Vert, `Color.green` | [210](../source/cfr/cal2panel.java#L210) |
| 8 | 7 | Jaune, `Color.yellow` | [211](../source/cfr/cal2panel.java#L211) |

`morph()` choisit `cols[morphc]` en même temps que la forme.
`mvector()` transmet ses composantes rouge, verte et bleue à trois `eint`,
avec la même durée de 2 000 ms que les paramètres géométriques. Les couleurs
intermédiaires sont donc elles aussi calculées par interpolation.
Sources : [source/cfr/cal2panel.java, ligne 119](../source/cfr/cal2panel.java#L119),
lignes [72–74](../source/cfr/cal2panel.java#L72),
[96–98](../source/cfr/cal2panel.java#L96) et
[source/cfr/eint.java, lignes 39–57](../source/cfr/eint.java#L39).

La fleur présente également des nuances simultanées : chaque pétale reçoit
un mélange déterministe de la couleur courante et du noir, selon son indice
`i`. Le facteur est `i / (n − 1)`, avec `n = 14`. Les pétales sont dessinés
du plus sombre au plus clair ; le dernier reçoit la couleur courante entière.
La boucle va de `i = 1` à `i = 13` : **elle dessine 13 pétales**, malgré la
valeur `npetals = 14`. Sources : [source/cfr/cal2panel.java, ligne 46](../source/cfr/cal2panel.java#L46),
lignes [146–167](../source/cfr/cal2panel.java#L146) et
[171–199](../source/cfr/cal2panel.java#L171).

**4. Comment la rotation est-elle implémentée, et à quel niveau ?**

**La rotation de la fleur est appliquée à la géométrie de chaque pétale par
la matrice de transformation `Ctm`, avant le tracé.** Elle est pilotée par
l’horloge, indépendamment des changements de configuration :

```java
long t = System.currentTimeMillis();
float rotval = (float)(t % 10000L) * 360.0f / 10000.0f;
```

Extrait de [source/cfr/cal2panel.java, lignes 144–145](../source/cfr/cal2panel.java#L144).
La phase angulaire parcourt **360° en 10 secondes**, soit 36° par seconde.
Elle dépend du temps système modulo 10 000 ms, et non du temps écoulé depuis
le lancement. Cela explique qu’une nouvelle exécution puisse commencer avec
une autre orientation, sans aucun hasard.

À chaque dessin, le programme place l’origine au centre de la fenêtre,
applique l’échelle commandée par la distance de la souris au centre, puis
dessine les pétales : [source/cfr/cal2panel.java, lignes 287–299](../source/cfr/cal2panel.java#L287).
Pour chacun, `petal()` sauvegarde la matrice, ajoute l’angle
`i * 360 / n + rotval`, dessine le même contour local, puis restaure la matrice.
Les angles ne s’accumulent donc pas d’un pétale au suivant. Le terme
`i * 360 / n` utilise une division entière, puis la phase flottante est ajoutée.
Source : [source/cfr/cal2panel.java, lignes 147–167](../source/cfr/cal2panel.java#L147).

La chaîne d’implémentation est précise :

| Étape | Code et lignes dans `source/cfr/Ctm.java` |
| --- | --- |
| `rotate()` modifie la matrice courante `gctm` | [167–169](../source/cfr/Ctm.java#L167) |
| `rotctm()` compose la rotation avec la matrice existante | [108–114](../source/cfr/Ctm.java#L108) |
| `MakeRotationMatrix()` convertit les degrés en radians et utilise sinus/cosinus | [81–92](../source/cfr/Ctm.java#L81) |
| `moveto()` et `curveto()` transforment les points, contrôles compris | [183–188](../source/cfr/Ctm.java#L183) et [214–223](../source/cfr/Ctm.java#L214) |
| `x()` et `y()` calculent les coordonnées de dessin avec `gctm` | [279–281](../source/cfr/Ctm.java#L279) et [291–293](../source/cfr/Ctm.java#L291) |
| `fill()` remplit le polygone résultant avec Java AWT | [237–241](../source/cfr/Ctm.java#L237) |

La transformation géométrique précède donc la subdivision des Béziers dans
`BCurve()` et le remplissage. Avec les coordonnées d’écran où `y` croît vers
le bas, ces formules produisent une rotation visuellement horaire.
Procyon confirme la matrice et sa composition dans
[source/procyon/Ctm.java, lignes 78–88 et 103–109](../source/procyon/Ctm.java#L78).

Il existe aussi **un angle local aux poignées de Bézier**, `d`, reçu sous le
nom `rot` dans `petal2()`. Il sert à construire les contrôles `A` et `B`
de la réponse 1 ; sa variation déforme le pétale. Cet angle est en radians
et s’interpole comme les autres paramètres. Par exemple, de la configuration
2 à la 3, il passe de `2.52134` à `-3.84251` radians, soit environ −364,62°
de variation, sans réduction modulo un tour. Ce mouvement des poignées se
superpose à la rotation générale. Sources :
[source/cfr/cal2panel.java, lignes 123–126](../source/cfr/cal2panel.java#L123),
lignes [205–206](../source/cfr/cal2panel.java#L205),
ligne [67](../source/cfr/cal2panel.java#L67) et
[source/cfr/efloat.java, lignes 52–56](../source/cfr/efloat.java#L52).

**5. Quelle est la forme initiale ? Est-elle fixe ou aléatoire ?**

**C’est toujours la configuration 1, rose, définie par le premier `addval()`.**
Voici ses paramètres exacts dans la décompilation :

```java
this.addval(15.5242f, 208.079f, 48.3322f, 2.13347f, 84, 295, 13.0f, 257, Color.pink);
```

Source : [source/cfr/cal2panel.java, ligne 204](../source/cfr/cal2panel.java#L204),
confirmée dans [source/procyon/cal2panel.java, ligne 203](../source/procyon/cal2panel.java#L203).
Le pétale initial est ainsi un contour fermé symétrique passant par
`(0, 0) → (84, 295) → (0, 257) → (−84, 295) → (0, 0)` en coordonnées locales.
Les huit paramètres de l’appel déterminent ses poignées selon la réponse 1.
La fleur entière répète ce pétale 13 fois avec les rotations et nuances
décrites plus haut. Sources : [source/cfr/cal2panel.java, lignes 122–168](../source/cfr/cal2panel.java#L122).

L’initialisation ne choisit aucune autre entrée : le constructeur appelle
`doinits()` avant `start()` ([source/cfr/cal2panel.java, lignes 242–247](../source/cfr/cal2panel.java#L242)).
Au premier `addval()`, les interpolateurs sont créés, puis **`mvector()` est
appelée deux fois avec les mêmes valeurs**
([lignes 78–100](../source/cfr/cal2panel.java#L78)).
Or `next(c)` met la valeur mémorisée `cx` dans le départ, puis `c` dans la
cible et dans `cx`. Le second appel rend donc le départ et la cible identiques
à la première configuration, aussi bien pour la géométrie que pour la couleur.
Sources : [source/cfr/efloat.java, lignes 21–25](../source/cfr/efloat.java#L21),
[source/cfr/eint.java, lignes 17–21](../source/cfr/eint.java#L17).
La fleur commence ainsi directement avec cette forme, sans transition depuis
un pétale nul ni depuis une autre configuration.

La **configuration initiale est fixe**, mais l’image affichée dépend aussi
de l’orientation donnée par l’horloge et de l’échelle donnée par la souris.
Avant tout événement de souris, `mx` et `my` valent zéro : dans la fenêtre
400 × 400 prévue par l’applet, la formule atteint alors le plafond d’échelle
`0.6`. Sources : [source/cfr/IdlePanel.java, lignes 13–14 et 63–80](../source/cfr/IdlePanel.java#L13),
[source/cfr/cal2.java, ligne 21](../source/cfr/cal2.java#L21),
[source/cfr/cal2panel.java, lignes 144–145](../source/cfr/cal2panel.java#L144)
et [288–297](../source/cfr/cal2panel.java#L288).

**Repérage de la version et vérification.** Les fichiers cités sont ceux du
commit `b4025fed7c87a33138884b37db2a7f99f8438fe4`, inchangés par cette analyse.
Les mécanismes ont été relus dans CFR et Procyon. Aucun appel à un générateur
aléatoire n’apparaît dans ces décompilations. L’appel isolé à
`System.currentTimeMillis()` au début de `doinits()` (CFR, ligne 203) ignore
son résultat : il ne sélectionne ni ne modifie les configurations.
Cette réponse établit le comportement à partir du code ; elle ne suppose
pas une intention artistique particulière.
