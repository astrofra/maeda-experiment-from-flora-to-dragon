# Flora — lire le bytecode Java de `petal2()`

**Oui : `javap`, fourni avec le JDK, permet de désassembler un fichier `.class`
en instructions lisibles.** Ce document montre le bytecode de `petal2()`
directement extrait de la classe archivée, puis le rapproche du Java décompilé.
Les noms comme `fload`, `dmul` ou `invokevirtual` représentent les instructions
de la machine virtuelle Java. La commande est décrite dans le
[manuel officiel de `javap`](https://docs.oracle.com/en/java/javase/25/docs/specs/man/javap.html).

Le fichier examiné est
[`archive/classes/cal2panel.class`](../archive/classes/cal2panel.class).
Le désassemblage complet existe déjà dans
[`evidence/cal2panel.javap.txt`, lignes 1122–1257](../evidence/cal2panel.javap.txt#L1122).
L’extrait ci-dessous a été revérifié avec `javap` **25.0.2**, le **5 octobre 2026**.
Il ne résulte pas d’une recompilation du Java décompilé.

Empreinte SHA-256 de la classe examinée :

```text
fe1c72d3608c91fa74852c6cb32a7b2f8231cd66cc731d8b2ee20cf637a87ca9
```

**Le Java auquel correspondent les instructions**

La reconstruction CFR se trouve dans
[`source/cfr/cal2panel.java`, lignes 122–133](../source/cfr/cal2panel.java#L122).
Procyon restitue la même construction dans
[`source/procyon/cal2panel.java`, lignes 124–135](../source/procyon/cal2panel.java#L124).
Le texte Java est une décompilation ; le fichier source historique n’a pas été
récupéré. L’extrait CFR est reproduit à l’indentation extérieure près.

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

**Repérer chaque ligne Java dans le bytecode**

Les nombres affichés à gauche du désassemblage sont des **positions en octets
depuis le début du code de la méthode**, appelées *offsets*. Ils ne désignent
pas des lignes Java. Certaines instructions occupent plusieurs octets, d’où
les sauts dans la numérotation.

| Ligne CFR | Opération Java | Offset de la première → dernière instruction |
| --- | --- | --- |
| 123 | Calcul et stockage de `ax` | 0 → 14 |
| 124 | Calcul et stockage de `ay` | 16 → 30 |
| 125 | Calcul et stockage de `bx` | 32 → 47 |
| 126 | Calcul et stockage de `by` | 49 → 64 |
| 127 | `this.ai.moveto(0.0f, 0.0f)` | 66 → 72 |
| 128 | Premier `curveto(...)` | 75 → 91 |
| 129 | Deuxième `curveto(...)` | 94 → 111 |
| 130 | Troisième `curveto(...)` | 114 → 136 |
| 131 | Quatrième `curveto(...)` | 139 → 153 |
| 132 | `this.ai.fill(gv)` | 156 → 161 |
| 133 | Fin de méthode, retour sans valeur | 164 |

La méthode contient **102 instructions, sur 165 octets de code**, offsets 0 à
164 inclus. Cette taille
ne comprend pas sa signature, ses tables de débogage ni le reste du `.class`.

**Comment lire les instructions**

La JVM utilise une **pile de calcul** : les chargements y déposent des valeurs,
les opérations prennent leurs arguments au sommet et y déposent leur résultat.
Les variables locales sont conservées à part, dans des emplacements numérotés
(*slots*). Ainsi, `fload_3` charge le `float` de l’emplacement 3 : ici, `arma`.

| Instruction rencontrée | Lecture |
| --- | --- |
| `iload`, `fload`, `aload` | Charger respectivement un entier, un `float`, une référence d’objet. |
| `fstore` | Retirer un `float` de la pile et le ranger dans une variable locale. |
| `i2f`, `f2d`, `d2f` | Convertir `int` → `float`, `float` → `double`, `double` → `float`. |
| `fconst_0` | Déposer la constante `0.0f`. |
| `dmul`, `fadd`, `fsub` | Multiplier en `double`, additionner ou soustraire en `float`. |
| `fneg`, `ineg` | Changer le signe d’un `float` ou d’un entier. |
| `getfield` | Lire un champ de l’objet chargé, ici `this.ai`. |
| `invokestatic`, `invokevirtual` | Appeler une méthode statique ou une méthode sur un objet. |
| `return` | Terminer une méthode sans valeur de retour. |

Ces noms et opérations sont définis dans le
[jeu d’instructions de la JVM](https://docs.oracle.com/javase/specs/jvms/se25/html/jvms-6.html).

Pour cette méthode, la table `LocalVariableTable` du `.class` conserve les
correspondances suivantes. **Ces noms sont présents dans l’archive**, ce qui
permet ici d’annoter les chargements sans inventer les noms de variables.

| Emplacement | Nom conservé | Type | Rôle |
| --- | --- | --- | --- |
| 0 | `this` | `cal2panel` | Objet sur lequel `petal2()` est appelée |
| 1 | `gv` | `java.awt.Graphics` | Paramètre |
| 2 | `loarm` | `float` | Paramètre |
| 3 | `arma` | `float` | Paramètre |
| 4 | `armb` | `float` | Paramètre |
| 5 | `rot` | `float` | Paramètre |
| 6 | `x` | `int` | Paramètre |
| 7 | `y` | `int` | Paramètre |
| 8 | `hiarm` | `float` | Paramètre |
| 9 | `hiy` | `int` | Paramètre |
| 10 | `ax` | `float` | Résultat local |
| 11 | `ay` | `float` | Résultat local |
| 12 | `bx` | `float` | Résultat local |
| 13 | `by` | `float` | Résultat local |

**Le bytecode complet de `petal2()`, annoté**

Toutes les instructions, leurs offsets et leurs références `#...` sont
conservés. Les commentaires explicatifs en français et les séparations en
groupes sont ajoutés pour cette lecture.

```text
public void petal2(java.awt.Graphics, float, float, float, float, int, int, float, int);
  descriptor: (Ljava/awt/Graphics;FFFFIIFI)V
  flags: (0x0001) ACC_PUBLIC
  Code:
    stack=7, locals=14, args_size=10

    // CFR 123 : float ax = (float)x - (float)((double)arma * Math.cos(rot));
      0: iload         6       // x
      2: i2f                   // x devient float
      3: fload_3               // arma
      4: f2d                   // arma devient double
      5: fload         5       // rot
      7: f2d                   // rot devient double pour Math.cos
      8: invokestatic  #162    // Method java/lang/Math.cos:(D)D
     11: dmul                  // (double)arma * cos((double)rot)
     12: d2f                   // produit reconverti en float
     13: fsub                  // (float)x moins ce produit
     14: fstore        10      // ax = résultat

    // CFR 124 : float ay = (float)y - (float)((double)arma * Math.sin(rot));
     16: iload         7       // y
     18: i2f
     19: fload_3               // arma
     20: f2d
     21: fload         5       // rot
     23: f2d
     24: invokestatic  #173    // Method java/lang/Math.sin:(D)D
     27: dmul
     28: d2f
     29: fsub
     30: fstore        11      // ay = résultat

    // CFR 125 : float bx = (float)x + (float)((double)armb * Math.cos(rot));
     32: iload         6       // x
     34: i2f
     35: fload         4       // armb
     37: f2d
     38: fload         5       // rot
     40: f2d
     41: invokestatic  #162    // Method java/lang/Math.cos:(D)D
     44: dmul
     45: d2f
     46: fadd                  // addition, cette fois
     47: fstore        12      // bx = résultat

    // CFR 126 : float by = (float)y + (float)((double)armb * Math.sin(rot));
     49: iload         7       // y
     51: i2f
     52: fload         4       // armb
     54: f2d
     55: fload         5       // rot
     57: f2d
     58: invokestatic  #173    // Method java/lang/Math.sin:(D)D
     61: dmul
     62: d2f
     63: fadd
     64: fstore        13      // by = résultat

    // CFR 127 : this.ai.moveto(0.0f, 0.0f);
     66: aload_0               // this
     67: getfield      #79     // Field ai:LCtm;
     70: fconst_0              // premier argument : 0.0f
     71: fconst_0              // deuxième argument : 0.0f
     72: invokevirtual #84     // Method Ctm.moveto:(FF)V

    // CFR 128 : this.ai.curveto(loarm, 0.0f, ax, ay, x, y);
     75: aload_0
     76: getfield      #79     // Field ai:LCtm;
     79: fload_2               // loarm
     80: fconst_0              // 0.0f
     81: fload         10      // ax
     83: fload         11      // ay
     85: iload         6       // x
     87: i2f                   // x converti en float
     88: iload         7       // y
     90: i2f                   // y converti en float
     91: invokevirtual #134    // Method Ctm.curveto:(FFFFFF)V

    // CFR 129 : this.ai.curveto(bx, by, hiarm, hiy, 0.0f, hiy);
     94: aload_0
     95: getfield      #79     // Field ai:LCtm;
     98: fload         12      // bx
    100: fload         13      // by
    102: fload         8       // hiarm
    104: iload         9       // hiy
    106: i2f
    107: fconst_0              // 0.0f
    108: iload         9       // hiy, à nouveau
    110: i2f
    111: invokevirtual #134    // Method Ctm.curveto:(FFFFFF)V

    // CFR 130 : this.ai.curveto(-hiarm, hiy, -bx, by, -x, y);
    114: aload_0
    115: getfield      #79     // Field ai:LCtm;
    118: fload         8       // hiarm
    120: fneg                  // -hiarm
    121: iload         9       // hiy
    123: i2f
    124: fload         12      // bx
    126: fneg                  // -bx
    127: fload         13      // by
    129: iload         6       // x, encore entier
    131: ineg                  // -x, calculé en entier
    132: i2f                   // puis conversion en float
    133: iload         7       // y
    135: i2f
    136: invokevirtual #134    // Method Ctm.curveto:(FFFFFF)V

    // CFR 131 : this.ai.curveto(-ax, ay, -loarm, 0.0f, 0.0f, 0.0f);
    139: aload_0
    140: getfield      #79     // Field ai:LCtm;
    143: fload         10      // ax
    145: fneg                  // -ax
    146: fload         11      // ay
    148: fload_2               // loarm
    149: fneg                  // -loarm
    150: fconst_0
    151: fconst_0
    152: fconst_0
    153: invokevirtual #134    // Method Ctm.curveto:(FFFFFF)V

    // CFR 132 : this.ai.fill(gv);
    156: aload_0
    157: getfield      #79     // Field ai:LCtm;
    160: aload_1               // gv
    161: invokevirtual #78     // Method Ctm.fill:(Ljava/awt/Graphics;)V

    // CFR 133 : fin de la méthode void
    164: return
```

Les références `#79`, `#134`, etc. sont des indices dans le **réservoir de
constantes de la classe** (*constant pool*). `javap` les résout en noms dans
ses commentaires : `#79` désigne ici le champ `ai`, `#134` la méthode `curveto`.
Ce ne sont pas des numéros d’instructions.

La [constant pool complète et les noms de variables](flora-cal2panel-constant-pool.md)
sont extraits dans un document séparé, qui détaille les renvois de `#162` vers
`Math.cos` et le lien entre le slot local 6 et le texte `x`, conservé à `#478`.

Dans les signatures, `F` désigne `float`, `I` désigne `int`, `D` désigne `double`
et `V` indique un retour `void`. `Ljava/awt/Graphics;` est une référence de type
`Graphics`. Ainsi, `(D)D` signifie « reçoit un `double`, renvoie un `double` »
et `(FFFFFF)V` signifie « reçoit six `float`, ne renvoie aucune valeur ».

L’en-tête indique 14 emplacements locaux et une pile de calcul de taille maximale
7. Le `args_size=10` inclut les neuf paramètres explicites et la référence
implicite `this`. Au moment d’un appel à `curveto`, la pile contient précisément
l’objet `ai` et ses six arguments `float`.

**Exemple : suivre le calcul de `ax` sur la pile**

Le sommet de la pile est à droite. Les expressions suivantes représentent les
valeurs manipulées ; les conversions restent explicites pour montrer leur ordre.

| Après l’offset | Contenu de la pile de calcul |
| --- | --- |
| 2 | `[(float)x]` |
| 4 | `[(float)x, (double)arma]` |
| 7 | `[(float)x, (double)arma, (double)rot]` |
| 8 | `[(float)x, (double)arma, Math.cos((double)rot)]` |
| 11 | `[(float)x, (double)arma * Math.cos((double)rot)]` |
| 12 | `[(float)x, (float)((double)arma * Math.cos((double)rot))]` |
| 13 | `[(float)x - (float)((double)arma * Math.cos((double)rot))]` |
| 14 | `[]` — le résultat est rangé dans `ax`, emplacement 10 |

La ligne Java compacte devient donc une succession de chargements,
conversions, appel trigonométrique, multiplication, soustraction et stockage.
Le passage par `double` est visible dans les instructions, même lorsque
la syntaxe Java laisse une conversion implicite, comme pour l’argument `rot`.

**Ce que cet extrait permet de vérifier**

Les calculs de `ax`, `ay`, `bx` et `by` sont effectués dans cet ordre. Le bytecode
appelle deux fois `Math.cos` et deux fois `Math.sin` : il ne stocke pas un sinus
et un cosinus communs aux quatre expressions. Chaque produit est calculé en
`double`, converti en `float`, puis ajouté ou soustrait en `float`.

On retrouve ensuite un appel à `moveto`, quatre appels à `curveto` et un appel
à `fill`. La construction par symétrie apparaît dans les changements de signe.
Pour `-x`, l’opposé est calculé en entier **avant** la conversion en `float`
(`ineg`, puis `i2f`, offsets 131–132).

`curveto` est bien une méthode de **`Ctm`**, la classe fournie avec l’œuvre.
Son calcul interne des Béziers n’est pas inclus dans le bytecode de `petal2` :
ces instructions lui transmettent les coordonnées. L’analyse de `curveto`,
`BCurve` et `fill` figure dans
[le document sur les Béziers et l’easing](flora-figures-01-03-code.md).

La `LineNumberTable` conservée dans le `.class` associe les dix groupes de calcul
et d’appels aux lignes historiques 213–217 et 219–223 ; elle associe le `return`
final à la ligne 208. **Ces numéros ne sont pas ceux des fichiers CFR ou Procyon.**
Les correspondances CFR du tableau sont établies en comparant les opérations.
Les noms de variables conservés ne permettent pas de retrouver la mise en page,
les commentaires ou l’écriture exacte des expressions du source historique.

**Reproduire l’extraction**

Depuis la racine du dépôt, avec un JDK fournissant `javap` :

```sh
javap -classpath archive/classes -c -p -s -l cal2panel \
  | awk '/^  public void petal2\(/ {show=1} /^  public void petal\(/ {show=0} show'
```

Cette commande affiche seulement `petal2`, avec son descripteur, ses instructions
et ses tables de lignes et de variables. `-c` demande le désassemblage, `-p`
inclut tous les membres, `-s` affiche les descripteurs et `-l` les tables de
débogage. Pour retrouver aussi le réservoir de constantes et les tailles
`stack`, `locals` et `args_size`, utiliser la version détaillée :

```sh
javap -classpath archive/classes -c -p -verbose cal2panel
```

Ces commandes lisent le `.class` archivé sans le modifier ni exécuter l’applet.
