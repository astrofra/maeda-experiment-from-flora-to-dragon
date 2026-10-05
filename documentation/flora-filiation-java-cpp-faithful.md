**Flora — un passage du Java décompilé au C++ fidèle**

Le passage le plus parlant est **`cal2panel.petal2()`**, la méthode qui construit
le contour d’un pétale. Ses dix instructions se retrouvent dans le même ordre
en Java et en C++ : calcul de quatre coordonnées, placement du point de départ,
quatre courbes de Bézier, puis remplissage. La parenté apparaît dans les types,
les expressions arithmétiques, les appels de méthodes et l’organisation en classes.

Le Java ci-dessous provient de **CFR 0.152** ; il s’agit d’une reconstruction
du bytecode, pas du fichier source original de Maeda. Le C++ est celui du
répertoire **`native-cpp-faithful/`**. Sa première ligne indique explicitement
qu’il traduit `source/cfr/cal2panel.java` :
[native-cpp-faithful/src/cal2panel.cpp, lignes 1–2](../native-cpp-faithful/src/cal2panel.cpp#L1).
La filiation entre ces deux versions est donc directement documentée dans le dépôt.

**L’extrait Java décompilé**

Fichier : [source/cfr/cal2panel.java, lignes 122–133](../source/cfr/cal2panel.java#L122).
La décompilation Procyon restitue la même construction dans
[source/procyon/cal2panel.java, lignes 124–135](../source/procyon/cal2panel.java#L124).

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

**Son équivalent C++ fidèle**

Fichier : [native-cpp-faithful/src/cal2panel.cpp, lignes 75–86](../native-cpp-faithful/src/cal2panel.cpp#L75).
Les deux blocs sont reproduits tels quels, à l’indentation extérieure près.

```cpp
void cal2panel::petal2(Graphics& gv, float loarm, float arma, float armb, float rot, int x, int y, float hiarm, int hiy) {
    float ax = (float)x - (float)((double)arma * std::cos((double)rot));
    float ay = (float)y - (float)((double)arma * std::sin((double)rot));
    float bx = (float)x + (float)((double)armb * std::cos((double)rot));
    float by = (float)y + (float)((double)armb * std::sin((double)rot));
    this->ai.moveto(0.0f, 0.0f);
    this->ai.curveto(loarm, 0.0f, ax, ay, x, y);
    this->ai.curveto(bx, by, hiarm, hiy, 0.0f, hiy);
    this->ai.curveto(-hiarm, hiy, -bx, by, -x, y);
    this->ai.curveto(-ax, ay, -loarm, 0.0f, 0.0f, 0.0f);
    this->ai.fill(gv);
}
```

**Ce qui se transmet d’une version à l’autre**

Les références Java du tableau renvoient à `source/cfr/cal2panel.java` ;
les références C++ à `native-cpp-faithful/src/cal2panel.cpp`.

| Élément conservé | Java : lignes | C++ : lignes | Ce que montre la correspondance |
| --- | --- | --- | --- |
| Nom `petal2`, retour `void`, huit paramètres géométriques dans le même ordre | [122](../source/cfr/cal2panel.java#L122) | [75](../native-cpp-faithful/src/cal2panel.cpp#L75) | La même opération reste une méthode de `cal2panel`. |
| Variables `ax`, `ay`, `bx`, `by`, types `float`, conversions et opérateurs | [123–126](../source/cfr/cal2panel.java#L123) | [76–79](../native-cpp-faithful/src/cal2panel.cpp#L76) | Les étapes du calcul des deux contrôles sont conservées. |
| Départ à l’origine, `moveto(0.0f, 0.0f)` | [127](../source/cfr/cal2panel.java#L127) | [80](../native-cpp-faithful/src/cal2panel.cpp#L80) | Le contour commence au même point. |
| Quatre appels `curveto()` avec les mêmes arguments | [128–131](../source/cfr/cal2panel.java#L128) | [81–84](../native-cpp-faithful/src/cal2panel.cpp#L81) | L’enchaînement des Béziers et les symétries par changement de signe restent lisibles. |
| Remplissage final, `fill(gv)` | [132](../source/cfr/cal2panel.java#L132) | [85](../native-cpp-faithful/src/cal2panel.cpp#L85) | La même séquence de construction se termine par une demande de dessin. |

Ce passage est particulièrement utile pour parler de filiation parce qu’il
conserve **la manière d’exprimer la forme** : les poignées sont calculées à
partir de longueurs et d’un angle, puis les quatre côtés courbes sont énoncés
successivement. Le lecteur peut suivre le même raisonnement géométrique dans
les deux langages, avec les mêmes noms, parenthèses, virgules, points-virgules
et accolades. Cette observation porte sur les extraits ci-dessus, sans supposer
que les noms reconstruits par CFR soient tous ceux du source historique.

**Les adaptations de langage visibles dans cet extrait**

`public void petal2(...)` devient `void cal2panel::petal2(...)` : en Java,
la définition se trouve dans la classe ; dans ce C++, son corps est écrit
dans le fichier `.cpp`, et `cal2panel::` précise la classe à laquelle il appartient.
La visibilité publique est déclarée dans le fichier d’en-tête, avec `public:`
à la ligne 10 et la déclaration de `petal2()` à la ligne 36 de
[native-cpp-faithful/src/cal2panel.hpp](../native-cpp-faithful/src/cal2panel.hpp#L9).
Le lien d’héritage est lui aussi conservé : `extends IdlePanel` en Java
([source/cfr/cal2panel.java, lignes 11–12](../source/cfr/cal2panel.java#L11))
correspond à `: public IdlePanel` en C++
([native-cpp-faithful/src/cal2panel.hpp, ligne 9](../native-cpp-faithful/src/cal2panel.hpp#L9)).

`this.ai` devient `this->ai` parce qu’en C++ `this` est un pointeur vers
l’objet courant. Le point reste présent dans `ai.curveto()` : dans ce port,
`ai` est un objet `Ctm` contenu dans `cal2panel`, déclaré `Ctm ai;`
([native-cpp-faithful/src/cal2panel.hpp, ligne 13](../native-cpp-faithful/src/cal2panel.hpp#L13)).
En Java, le champ contient une référence vers l’objet créé par `new Ctm()`
([source/cfr/cal2panel.java, ligne 15](../source/cfr/cal2panel.java#L15)).
La proximité syntaxique s’accompagne donc d’une adaptation du stockage des objets.

`Graphics gv` devient `Graphics& gv` dans les signatures
([Java, ligne 122](../source/cfr/cal2panel.java#L122) ;
[C++, ligne 75](../native-cpp-faithful/src/cal2panel.cpp#L75)).
En Java, la valeur de la référence à l’objet est passée en argument ;
en C++, `&` déclare ici un paramètre référence. Dans les deux cas, l’appel
utilise l’objet graphique fourni sans en copier le contenu.
Le type C++ est toutefois **`host::Graphics`**, la classe d’adaptation du port :
son nom abrégé vient du `using` à la ligne 8 de
[native-cpp-faithful/src/cal2panel.cpp](../native-cpp-faithful/src/cal2panel.cpp#L8),
et son interface est définie dans
[native-cpp-faithful/src/host.hpp, lignes 41–54](../native-cpp-faithful/src/host.hpp#L41).
Le `Graphics` Java est importé depuis AWT à la ligne 6 de
[source/cfr/cal2panel.java](../source/cfr/cal2panel.java#L6).

Enfin, `Math.cos(rot)` devient `std::cos((double)rot)`, et de même pour le sinus
([Java, lignes 123–126](../source/cfr/cal2panel.java#L123) ;
[C++, lignes 76–79](../native-cpp-faithful/src/cal2panel.cpp#L76)).
Java convertit l’argument `float` en `double` pour `Math.cos` et `Math.sin`.
Le C++ rend cette conversion explicite pour sélectionner la surcharge en
double précision. Il conserve aussi la conversion du produit en `float`
avant l’addition ou la soustraction. C’est un exemple concret de fidélité :
la traduction préserve les étapes numériques, jusque dans les conversions.
Ces appels à des bibliothèques mathématiques différentes ne constituent pas,
à eux seuls, une garantie d’identité bit à bit sur toutes les plateformes.

Analyse du 5 octobre 2026. Les fichiers cités correspondent au commit
`bb85c32600f4dbaa01e12fb67cd6804a05e41a75`. Les deux extraits ont été vérifiés
contre ces fichiers ; aucun code de l’application n’a été modifié.
