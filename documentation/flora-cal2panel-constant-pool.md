# Flora — la constant pool de `cal2panel.class`

Voici la **constant pool complète de la classe archivée `cal2panel`**, avec ses
indices d’origine et les repères nécessaires pour y retrouver les noms utilisés
par `petal2`. La constant pool appartient à toute la classe : elle est partagée
par ses méthodes.

Extraction du **5 octobre 2026** avec `javap` **25.0.2**, depuis
[`archive/classes/cal2panel.class`](../archive/classes/cal2panel.class).
Le bloc complet en fin de document correspond exactement à celui du
[désassemblage déjà archivé](../evidence/cal2panel.javap.txt#L12).
Il contient **520 entrées**, numérotées de `#1` à `#522`, avec deux indices réservés
après les constantes `Long` : `#259` et `#263` ne sont pas des entrées manquantes.

SHA-256 du `.class` :

```text
fe1c72d3608c91fa74852c6cb32a7b2f8231cd66cc731d8b2ee20cf637a87ca9
```

**Ce que contient la constant pool**

Elle rassemble des constantes numériques, des textes, des noms de classes et
des références symboliques aux champs et aux méthodes. Une référence de méthode
indique une classe, un nom et une signature ; elle ne contient pas le code de la
méthode. Les entrées `Utf8` stockent notamment les textes de ces noms.
Voir la [spécification de la constant pool](https://docs.oracle.com/javase/specs/jvms/se25/html/jvms-4.html#jvms-4.4).

**Les références utilisées dans le bytecode de `petal2`**

| Instruction | Entrée | Désignation résolue |
| --- | --- | --- |
| `invokestatic #162` | `Methodref` | `java/lang/Math.cos:(D)D` |
| `invokestatic #173` | `Methodref` | `java/lang/Math.sin:(D)D` |
| `getfield #79` | `Fieldref` | `cal2panel.ai:LCtm;` |
| `invokevirtual #84` | `Methodref` | `Ctm.moveto:(FF)V` |
| `invokevirtual #134` | `Methodref` | `Ctm.curveto:(FFFFFF)V` |
| `invokevirtual #78` | `Methodref` | `Ctm.fill:(Ljava/awt/Graphics;)V` |

L’entrée `#74`, utilisée ailleurs dans `cal2panel` pour appeler `petal2`, désigne
`cal2panel.petal2:(Ljava/awt/Graphics;FFFFIIFI)V`.
Ces références se lisent à côté du
[bytecode annoté de `petal2`](flora-petal2-bytecode.md).

**Exemple : retrouver `Math.cos` à partir de `#162`**

Les entrées ci-dessous sont extraites sans modification ; leur ordre est adapté
pour suivre les renvois.

```text
  #162 = Methodref          #60.#275      // java/lang/Math.cos:(D)D
   #60 = Class              #307          // java/lang/Math
  #307 = Utf8               java/lang/Math
  #275 = NameAndType        #415:#464     // cos:(D)D
  #415 = Utf8               cos
  #464 = Utf8               (D)D
```

Le parcours est le suivant :

```text
invokestatic #162
             │
             └── Methodref #60.#275
                           │   │
                           │   └── NameAndType #415:#464
                           │                    │    └── "(D)D"
                           │                    └─────── "cos"
                           └── Class #307 ────────────── "java/lang/Math"
```

On obtient donc la méthode `cos` de `java.lang.Math`, recevant un `double` et
renvoyant un `double`. Dans la ligne `Methodref #60.#275`, le point sépare deux
indices ; il ne représente pas un nombre décimal.

**Exemple : retrouver le champ `this.ai`**

```text
   #79 = Fieldref           #61.#217      // cal2panel.ai:LCtm;
   #61 = Class              #360          // cal2panel
  #360 = Utf8               cal2panel
  #217 = NameAndType        #407:#438     // ai:LCtm;
  #407 = Utf8               ai
  #438 = Utf8               LCtm;
```

`getfield #79` désigne ainsi le champ nommé `ai` de `cal2panel`, de type `Ctm`.
Le bytecode charge d’abord `this` avec `aload_0`, puis lit son champ `ai`.

**Les noms des paramètres et des variables locales de `petal2`**

Les textes `x`, `arma`, `rot` ou `ax` figurent eux aussi dans la constant pool.
La **`LocalVariableTable`**, propre à la méthode, relie un emplacement local à
son nom et à son type, par des indices dans cette pool, pour une portion du code.
Cette table de débogage est facultative ; elle est conservée dans notre archive.
Voir la [définition de `LocalVariableTable`](https://docs.oracle.com/javase/specs/jvms/se25/html/jvms-4.html#jvms-4.7.13).

| Emplacement local (*slot*) | Nom | Index du nom dans la pool | Descripteur du type | Index du descripteur |
| --- | --- | --- | --- | --- |
| 0 | `this` | `#501` | `Lcal2panel;` | `#397` |
| 1 | `gv` | `#319` | `Ljava/awt/Graphics;` | `#364` |
| 2 | `loarm` | `#512` | `F` | `#507` |
| 3 | `arma` | `#467` | `F` | `#507` |
| 4 | `armb` | `#465` | `F` | `#507` |
| 5 | `rot` | `#354` | `F` | `#507` |
| 6 | `x` | `#478` | `I` | `#506` |
| 7 | `y` | `#477` | `I` | `#506` |
| 8 | `hiarm` | `#315` | `F` | `#507` |
| 9 | `hiy` | `#384` | `I` | `#506` |
| 10 | `ax` | `#404` | `F` | `#507` |
| 11 | `ay` | `#401` | `F` | `#507` |
| 12 | `bx` | `#389` | `F` | `#507` |
| 13 | `by` | `#387` | `F` | `#507` |

Pour l’exemple discuté :

```text
iload 6
      └── charge l’entier de l’emplacement local 6

LocalVariableTable de petal2
      └── slot 6 → nom #478 → "x"
                → type #506 → "I" (int)
```

**`6` et `#478` désignent donc deux choses différentes.** L’instruction `iload 6`
utilise directement le slot ; elle ne consulte pas le texte `x` pour charger sa
valeur. De même, `fstore 10` range le résultat dans le slot 10, dont le nom `ax`
est conservé séparément à l’entrée `#404`.

Le champ d’objet `ai` est désigné par une `Fieldref`. Les paramètres et variables
locales de cette méthode sont chargés ou stockés par leur numéro de slot.
Les noms dans la pool sont des textes ; les valeurs courantes de `x`, `rot` ou
`ax` pendant un appel ne sont pas stockées dans la constant pool.

Voici la table de débogage telle que `javap` l’affiche, avec les noms déjà résolus :

```text
      LocalVariableTable:
        Start  Length  Slot  Name   Signature
            0     165     0  this   Lcal2panel;
            0     165     1    gv   Ljava/awt/Graphics;
            0     165     2 loarm   F
            0     165     3  arma   F
            0     165     4  armb   F
            0     165     5   rot   F
            0     165     6     x   I
            0     165     7     y   I
            0     165     8 hiarm   F
            0     165     9   hiy   I
           16     149    10    ax   F
           32     133    11    ay   F
           49     116    12    bx   F
           66      99    13    by   F
```

`Start` indique un offset dans le code de `petal2` ; `Length` est la longueur en
octets de la zone à laquelle l’information s’applique. Pour `ax`, la zone débute
à l’offset 16, juste après `fstore 10`, et se termine à l’offset 165 exclu.

**Reproduire l’extraction complète**

Depuis la racine du dépôt :

```sh
javap -classpath archive/classes -verbose -p cal2panel \
  | awk '/^Constant pool:/ {show=1} /^\{/ {show=0} show'
```

La commande lit la classe archivée sans la recompiler ni exécuter l’applet.
Les textes après `//` sont les commentaires de résolution produits par `javap`.
Les indices `#...` sont propres à ce fichier `.class` ; un autre compilateur ou
une autre compilation peut produire des indices différents.

**Constant pool complète — sortie de `javap`**

Le bloc suivant conserve toutes les entrées et leur ordre, y compris celles
qui concernent les autres méthodes de `cal2panel`.

```text
Constant pool:
    #1 = String             #314          // NOVEMBER
    #2 = String             #470          // APRIL
    #3 = String             #442          // OCTOBER
    #4 = String             #353          // FEBRUARY
    #5 = String             #431          // MAY
    #6 = Float              360.0f
    #7 = Float              260.864f
    #8 = Float              10000.0f
    #9 = String             #468          // JANUARY
   #10 = Float              -3.84251f
   #11 = Float              208.079f
   #12 = Float              160.178f
   #13 = Float              152.856f
   #14 = String             #395          // JUNE
   #15 = Float              140.688f
   #16 = Float              125.575f
   #17 = Float              114.983f
   #18 = Float              107.517f
   #19 = String             #410          // JULY
   #20 = Float              94.6256f
   #21 = Float              90.7965f
   #22 = Float              83.1865f
   #23 = Float              80.1561f
   #24 = Float              76.0592f
   #25 = Float              72.2772f
   #26 = Float              64.2806f
   #27 = Float              60.1664f
   #28 = Float              58.0086f
   #29 = String             #295          // SEPTEMBER
   #30 = Float              54.0833f
   #31 = Float              50.04f
   #32 = Float              48.3322f
   #33 = Float              47.8853f
   #34 = String             #366          // MARCH
   #35 = Float              43.0f
   #36 = String             #476          // DECEMBER
   #37 = Float              35.3553f
   #38 = Float              30.2655f
   #39 = Float              30.0666f
   #40 = String             #491          // AUGUST
   #41 = Float              20.6155f
   #42 = Float              15.2643f
   #43 = Float              15.5242f
   #44 = Float              15.8114f
   #45 = Float              13.0f
   #46 = Float              12.0416f
   #47 = Float              9.21954f
   #48 = Float              2.13347f
   #49 = Float              2.52134f
   #50 = Float              2.64723f
   #51 = Float              1.5153f
   #52 = Float              0.6f
   #53 = Float              0.1f
   #54 = Float              0.855933f
   #55 = Float              0.321751f
   #56 = Float              0.566227f
   #57 = Class              #359          // java/lang/Integer
   #58 = Class              #381          // java/lang/System
   #59 = Class              #313          // cal2
   #60 = Class              #307          // java/lang/Math
   #61 = Class              #360          // cal2panel
   #62 = Class              #471          // java/awt/Rectangle
   #63 = Class              #406          // IdlePanel
   #64 = Class              #393          // java/lang/String
   #65 = Class              #335          // eint
   #66 = Class              #351          // efloat
   #67 = Class              #423          // java/util/Date
   #68 = Class              #297          // Ctm
   #69 = Class              #402          // java/awt/Component
   #70 = Class              #417          // java/awt/Image
   #71 = Class              #488          // java/awt/Color
   #72 = Class              #355          // java/awt/Graphics
   #73 = Methodref          #68.#224      // Ctm."<init>":()V
   #74 = Methodref          #61.#265      // cal2panel.petal2:(Ljava/awt/Graphics;FFFFIIFI)V
   #75 = Methodref          #70.#184      // java/awt/Image.getGraphics:()Ljava/awt/Graphics;
   #76 = Methodref          #72.#256      // java/awt/Graphics.drawRect:(IIII)V
   #77 = Methodref          #60.#188      // java/lang/Math.sqrt:(D)D
   #78 = Methodref          #68.#250      // Ctm.fill:(Ljava/awt/Graphics;)V
   #79 = Fieldref           #61.#217      // cal2panel.ai:LCtm;
   #80 = Methodref          #64.#199      // java/lang/String.charAt:(I)C
   #81 = Fieldref           #61.#220      // cal2panel.d:Lefloat;
   #82 = Methodref          #61.#181      // cal2panel.addval:(FFFFIIFILjava/awt/Color;)V
   #83 = Fieldref           #62.#257      // java/awt/Rectangle.height:I
   #84 = Methodref          #68.#207      // Ctm.moveto:(FF)V
   #85 = Fieldref           #61.#222      // cal2panel.rimws:[I
   #86 = Fieldref           #61.#234      // cal2panel.gs:[F
   #87 = Methodref          #66.#215      // efloat.next:(F)V
   #88 = Fieldref           #61.#206      // cal2panel.morphc:I
   #89 = Fieldref           #61.#242      // cal2panel.maedaim:Ljava/awt/Image;
   #90 = Methodref          #72.#189      // java/awt/Graphics.fillRect:(IIII)V
   #91 = Methodref          #64.#249      // java/lang/String.length:()I
   #92 = Methodref          #72.#202      // java/awt/Graphics.drawImage:(Ljava/awt/Image;IILjava/awt/image/ImageObserver;)Z
   #93 = Fieldref           #71.#198      // java/awt/Color.green:Ljava/awt/Color;
   #94 = Methodref          #69.#205      // java/awt/Component.createImage:(II)Ljava/awt/Image;
   #95 = Methodref          #71.#232      // java/awt/Color."<init>":(III)V
   #96 = Fieldref           #61.#240      // cal2panel.stmo:[Ljava/lang/String;
   #97 = Methodref          #61.#260      // cal2panel.drawdate:(Ljava/awt/Graphics;)V
   #98 = Fieldref           #62.#186      // java/awt/Rectangle.width:I
   #99 = Methodref          #68.#204      // Ctm.scale:(FF)V
  #100 = Fieldref           #71.#274      // java/awt/Color.white:Ljava/awt/Color;
  #101 = Fieldref           #61.#287      // cal2panel.colb:Leint;
  #102 = Methodref          #61.#190      // cal2panel.morph:()V
  #103 = Methodref          #72.#211      // java/awt/Graphics.drawLine:(IIII)V
  #104 = Fieldref           #71.#279      // java/awt/Color.yellow:Ljava/awt/Color;
  #105 = Fieldref           #61.#248      // cal2panel.ds:[F
  #106 = Methodref          #68.#286      // Ctm.translate:(FF)V
  #107 = Methodref          #67.#224      // java/util/Date."<init>":()V
  #108 = Methodref          #65.#187      // eint.next:(I)V
  #109 = Fieldref           #61.#192      // cal2panel.shisimh:I
  #110 = Fieldref           #61.#223      // cal2panel.nmorphs:I
  #111 = Fieldref           #61.#195      // cal2panel.dimo:[I
  #112 = Methodref          #61.#218      // cal2panel.petal:(Ljava/awt/Graphics;)V
  #113 = Fieldref           #71.#231      // java/awt/Color.orange:Ljava/awt/Color;
  #114 = Fieldref           #61.#216      // cal2panel.colg:Leint;
  #115 = Fieldref           #61.#238      // cal2panel.bimh:I
  #116 = Methodref          #65.#201      // eint.val:()I
  #117 = Methodref          #70.#209      // java/awt/Image.getHeight:(Ljava/awt/image/ImageObserver;)I
  #118 = Fieldref           #61.#241      // cal2panel.cs:[F
  #119 = Methodref          #66.#208      // efloat.val:()F
  #120 = Fieldref           #61.#273      // cal2panel.gdur:I
  #121 = Methodref          #57.#200      // java/lang/Integer.toString:(I)Ljava/lang/String;
  #122 = Fieldref           #61.#245      // cal2panel.shisimw:I
  #123 = Fieldref           #71.#285      // java/awt/Color.pink:Ljava/awt/Color;
  #124 = Fieldref           #61.#284      // cal2panel.startmorph:J
  #125 = Fieldref           #61.#194      // cal2panel.rims:[Ljava/awt/Image;
  #126 = Methodref          #70.#268      // java/awt/Image.getWidth:(Ljava/awt/image/ImageObserver;)I
  #127 = Fieldref           #61.#212      // cal2panel.c:Lefloat;
  #128 = Fieldref           #61.#210      // cal2panel.colr:Leint;
  #129 = Fieldref           #61.#247      // cal2panel.curm:I
  #130 = Fieldref           #61.#229      // cal2panel.maxmorphs:I
  #131 = Fieldref           #61.#246      // cal2panel.rimh:I
  #132 = Methodref          #67.#235      // java/util/Date.getDate:()I
  #133 = Methodref          #71.#255      // java/awt/Color.getBlue:()I
  #134 = Methodref          #68.#197      // Ctm.curveto:(FFFFFF)V
  #135 = Fieldref           #61.#269      // cal2panel.bs:[F
  #136 = Fieldref           #71.#236      // java/awt/Color.red:Ljava/awt/Color;
  #137 = Methodref          #63.#277      // IdlePanel.start:()V
  #138 = Fieldref           #61.#193      // cal2panel.b:Lefloat;
  #139 = Fieldref           #61.#203      // cal2panel.hs:[I
  #140 = Fieldref           #61.#254      // cal2panel.shisim:Ljava/awt/Image;
  #141 = Methodref          #63.#224      // IdlePanel."<init>":()V
  #142 = Fieldref           #61.#244      // cal2panel.h:Leint;
  #143 = Methodref          #68.#237      // Ctm.rotate:(F)V
  #144 = Methodref          #71.#225      // java/awt/Color.getGreen:()I
  #145 = Fieldref           #61.#253      // cal2panel.drawtime:J
  #146 = Fieldref           #71.#221      // java/awt/Color.black:Ljava/awt/Color;
  #147 = Fieldref           #61.#276      // cal2panel.curd:I
  #148 = Fieldref           #61.#180      // cal2panel.bims:[Ljava/awt/Image;
  #149 = Fieldref           #71.#283      // java/awt/Color.blue:Ljava/awt/Color;
  #150 = Fieldref           #61.#261      // cal2panel.as:[F
  #151 = Fieldref           #61.#182      // cal2panel.a:Lefloat;
  #152 = Fieldref           #61.#266      // cal2panel.cols:[Ljava/awt/Color;
  #153 = Methodref          #68.#239      // Ctm.pop:()V
  #154 = Methodref          #69.#228      // java/awt/Component.bounds:()Ljava/awt/Rectangle;
  #155 = Methodref          #71.#227      // java/awt/Color.getRed:()I
  #156 = Methodref          #65.#267      // eint."<init>":(I)V
  #157 = Fieldref           #61.#264      // cal2panel.fs:[I
  #158 = Fieldref           #61.#196      // cal2panel.bimws:[I
  #159 = Fieldref           #61.#243      // cal2panel.maedaimh:I
  #160 = Fieldref           #71.#281      // java/awt/Color.darkGray:Ljava/awt/Color;
  #161 = Methodref          #67.#191      // java/util/Date.getMonth:()I
  #162 = Methodref          #60.#275      // java/lang/Math.cos:(D)D
  #163 = Fieldref           #61.#185      // cal2panel.f:Leint;
  #164 = Methodref          #58.#252      // java/lang/System.currentTimeMillis:()J
  #165 = Methodref          #66.#267      // efloat."<init>":(I)V
  #166 = Fieldref           #63.#270      // IdlePanel.my:I
  #167 = Methodref          #68.#278      // Ctm.push:()V
  #168 = Fieldref           #61.#251      // cal2panel.g:Lefloat;
  #169 = Methodref          #61.#213      // cal2panel.blend:(Ljava/awt/Color;Ljava/awt/Color;F)Ljava/awt/Color;
  #170 = Fieldref           #61.#230      // cal2panel.im:Ljava/awt/Image;
  #171 = Methodref          #61.#219      // cal2panel.mvector:(FFFFIIFILjava/awt/Color;)V
  #172 = Fieldref           #61.#233      // cal2panel.npetals:I
  #173 = Methodref          #60.#272      // java/lang/Math.sin:(D)D
  #174 = Methodref          #61.#214      // cal2panel.doinits:()V
  #175 = Fieldref           #61.#226      // cal2panel.es:[I
  #176 = Fieldref           #61.#183      // cal2panel.maedaimw:I
  #177 = Fieldref           #61.#271      // cal2panel.e:Leint;
  #178 = Fieldref           #63.#282      // IdlePanel.mx:I
  #179 = Methodref          #72.#280      // java/awt/Graphics.setColor:(Ljava/awt/Color;)V
  #180 = NameAndType        #453:#452     // bims:[Ljava/awt/Image;
  #181 = NameAndType        #383:#318     // addval:(FFFFIIFILjava/awt/Color;)V
  #182 = NameAndType        #498:#388     // a:Lefloat;
  #183 = NameAndType        #325:#506     // maedaimw:I
  #184 = NameAndType        #357:#519     // getGraphics:()Ljava/awt/Graphics;
  #185 = NameAndType        #492:#332     // f:Leint;
  #186 = NameAndType        #344:#506     // width:I
  #187 = NameAndType        #312:#373     // next:(I)V
  #188 = NameAndType        #413:#464     // sqrt:(D)D
  #189 = NameAndType        #509:#460     // fillRect:(IIII)V
  #190 = NameAndType        #499:#475     // morph:()V
  #191 = NameAndType        #411:#483     // getMonth:()I
  #192 = NameAndType        #341:#506     // shisimh:I
  #193 = NameAndType        #496:#388     // b:Lefloat;
  #194 = NameAndType        #356:#452     // rims:[Ljava/awt/Image;
  #195 = NameAndType        #403:#459     // dimo:[I
  #196 = NameAndType        #343:#459     // bimws:[I
  #197 = NameAndType        #358:#472     // curveto:(FFFFFF)V
  #198 = NameAndType        #338:#426     // green:Ljava/awt/Color;
  #199 = NameAndType        #400:#386     // charAt:(I)C
  #200 = NameAndType        #447:#326     // toString:(I)Ljava/lang/String;
  #201 = NameAndType        #337:#483     // val:()I
  #202 = NameAndType        #500:#517     // drawImage:(Ljava/awt/Image;IILjava/awt/image/ImageObserver;)Z
  #203 = NameAndType        #308:#459     // hs:[I
  #204 = NameAndType        #515:#416     // scale:(FF)V
  #205 = NameAndType        #302:#424     // createImage:(II)Ljava/awt/Image;
  #206 = NameAndType        #348:#506     // morphc:I
  #207 = NameAndType        #436:#416     // moveto:(FF)V
  #208 = NameAndType        #337:#485     // val:()F
  #209 = NameAndType        #454:#448     // getHeight:(Ljava/awt/image/ImageObserver;)I
  #210 = NameAndType        #422:#332     // colr:Leint;
  #211 = NameAndType        #306:#460     // drawLine:(IIII)V
  #212 = NameAndType        #495:#388     // c:Lefloat;
  #213 = NameAndType        #446:#372     // blend:(Ljava/awt/Color;Ljava/awt/Color;F)Ljava/awt/Color;
  #214 = NameAndType        #396:#475     // doinits:()V
  #215 = NameAndType        #312:#391     // next:(F)V
  #216 = NameAndType        #427:#332     // colg:Leint;
  #217 = NameAndType        #407:#438     // ai:LCtm;
  #218 = NameAndType        #518:#463     // petal:(Ljava/awt/Graphics;)V
  #219 = NameAndType        #450:#318     // mvector:(FFFFIIFILjava/awt/Color;)V
  #220 = NameAndType        #494:#388     // d:Lefloat;
  #221 = NameAndType        #502:#426     // black:Ljava/awt/Color;
  #222 = NameAndType        #516:#459     // rimws:[I
  #223 = NameAndType        #473:#506     // nmorphs:I
  #224 = NameAndType        #345:#475     // "<init>":()V
  #225 = NameAndType        #365:#483     // getGreen:()I
  #226 = NameAndType        #342:#459     // es:[I
  #227 = NameAndType        #291:#483     // getRed:()I
  #228 = NameAndType        #299:#479     // bounds:()Ljava/awt/Rectangle;
  #229 = NameAndType        #305:#506     // maxmorphs:I
  #230 = NameAndType        #303:#510     // im:Ljava/awt/Image;
  #231 = NameAndType        #346:#426     // orange:Ljava/awt/Color;
  #232 = NameAndType        #345:#437     // "<init>":(III)V
  #233 = NameAndType        #420:#506     // npetals:I
  #234 = NameAndType        #321:#461     // gs:[F
  #235 = NameAndType        #521:#483     // getDate:()I
  #236 = NameAndType        #466:#426     // red:Ljava/awt/Color;
  #237 = NameAndType        #432:#391     // rotate:(F)V
  #238 = NameAndType        #455:#506     // bimh:I
  #239 = NameAndType        #445:#475     // pop:()V
  #240 = NameAndType        #449:#290     // stmo:[Ljava/lang/String;
  #241 = NameAndType        #370:#461     // cs:[F
  #242 = NameAndType        #347:#510     // maedaim:Ljava/awt/Image;
  #243 = NameAndType        #329:#506     // maedaimh:I
  #244 = NameAndType        #489:#332     // h:Leint;
  #245 = NameAndType        #336:#506     // shisimw:I
  #246 = NameAndType        #363:#506     // rimh:I
  #247 = NameAndType        #328:#506     // curm:I
  #248 = NameAndType        #349:#461     // ds:[F
  #249 = NameAndType        #511:#483     // length:()I
  #250 = NameAndType        #323:#463     // fill:(Ljava/awt/Graphics;)V
  #251 = NameAndType        #490:#388     // g:Lefloat;
  #252 = NameAndType        #414:#481     // currentTimeMillis:()J
  #253 = NameAndType        #309:#505     // drawtime:J
  #254 = NameAndType        #522:#510     // shisim:Ljava/awt/Image;
  #255 = NameAndType        #457:#483     // getBlue:()I
  #256 = NameAndType        #394:#460     // drawRect:(IIII)V
  #257 = NameAndType        #440:#506     // height:I
  #258 = Long               10000l
  #260 = NameAndType        #443:#463     // drawdate:(Ljava/awt/Graphics;)V
  #261 = NameAndType        #405:#461     // as:[F
  #262 = Long               -1l
  #264 = NameAndType        #330:#459     // fs:[I
  #265 = NameAndType        #300:#425     // petal2:(Ljava/awt/Graphics;FFFFIIFI)V
  #266 = NameAndType        #421:#435     // cols:[Ljava/awt/Color;
  #267 = NameAndType        #345:#373     // "<init>":(I)V
  #268 = NameAndType        #371:#448     // getWidth:(Ljava/awt/image/ImageObserver;)I
  #269 = NameAndType        #390:#461     // bs:[F
  #270 = NameAndType        #503:#506     // my:I
  #271 = NameAndType        #493:#332     // e:Leint;
  #272 = NameAndType        #513:#464     // sin:(D)D
  #273 = NameAndType        #289:#506     // gdur:I
  #274 = NameAndType        #293:#426     // white:Ljava/awt/Color;
  #275 = NameAndType        #415:#464     // cos:(D)D
  #276 = NameAndType        #331:#506     // curd:I
  #277 = NameAndType        #298:#475     // start:()V
  #278 = NameAndType        #327:#475     // push:()V
  #279 = NameAndType        #304:#426     // yellow:Ljava/awt/Color;
  #280 = NameAndType        #439:#520     // setColor:(Ljava/awt/Color;)V
  #281 = NameAndType        #352:#426     // darkGray:Ljava/awt/Color;
  #282 = NameAndType        #504:#506     // mx:I
  #283 = NameAndType        #369:#426     // blue:Ljava/awt/Color;
  #284 = NameAndType        #296:#505     // startmorph:J
  #285 = NameAndType        #430:#426     // pink:Ljava/awt/Color;
  #286 = NameAndType        #469:#416     // translate:(FF)V
  #287 = NameAndType        #428:#332     // colb:Leint;
  #288 = Utf8               mim
  #289 = Utf8               gdur
  #290 = Utf8               [Ljava/lang/String;
  #291 = Utf8               getRed
  #292 = Utf8               (Ljava/awt/Image;Ljava/awt/Image;[Ljava/awt/Image;[Ljava/awt/Image;)V
  #293 = Utf8               white
  #294 = Utf8               LineNumberTable
  #295 = Utf8               SEPTEMBER
  #296 = Utf8               startmorph
  #297 = Utf8               Ctm
  #298 = Utf8               start
  #299 = Utf8               bounds
  #300 = Utf8               petal2
  #301 = Utf8               ndays
  #302 = Utf8               createImage
  #303 = Utf8               im
  #304 = Utf8               yellow
  #305 = Utf8               maxmorphs
  #306 = Utf8               drawLine
  #307 = Utf8               java/lang/Math
  #308 = Utf8               hs
  #309 = Utf8               drawtime
  #310 = Utf8               redraw
  #311 = Utf8               per
  #312 = Utf8               next
  #313 = Utf8               cal2
  #314 = Utf8               NOVEMBER
  #315 = Utf8               hiarm
  #316 = Utf8               dist
  #317 = Utf8               Ljava/awt/Event;
  #318 = Utf8               (FFFFIIFILjava/awt/Color;)V
  #319 = Utf8               gv
  #320 = Utf8               rotval
  #321 = Utf8               gs
  #322 = Utf8               gn
  #323 = Utf8               fill
  #324 = Utf8               cury
  #325 = Utf8               maedaimw
  #326 = Utf8               (I)Ljava/lang/String;
  #327 = Utf8               push
  #328 = Utf8               curm
  #329 = Utf8               maedaimh
  #330 = Utf8               fs
  #331 = Utf8               curd
  #332 = Utf8               Leint;
  #333 = Utf8               Ljava/awt/Rectangle;
  #334 = Utf8               Exceptions
  #335 = Utf8               eint
  #336 = Utf8               shisimw
  #337 = Utf8               val
  #338 = Utf8               green
  #339 = Utf8               g2
  #340 = Utf8               ev
  #341 = Utf8               shisimh
  #342 = Utf8               es
  #343 = Utf8               bimws
  #344 = Utf8               width
  #345 = Utf8               <init>
  #346 = Utf8               orange
  #347 = Utf8               maedaim
  #348 = Utf8               morphc
  #349 = Utf8               ds
  #350 = Utf8               LocalVariableTable
  #351 = Utf8               efloat
  #352 = Utf8               darkGray
  #353 = Utf8               FEBRUARY
  #354 = Utf8               rot
  #355 = Utf8               java/awt/Graphics
  #356 = Utf8               rims
  #357 = Utf8               getGraphics
  #358 = Utf8               curveto
  #359 = Utf8               java/lang/Integer
  #360 = Utf8               cal2panel
  #361 = Utf8               curdy
  #362 = Utf8               mouseUp
  #363 = Utf8               rimh
  #364 = Utf8               Ljava/awt/Graphics;
  #365 = Utf8               getGreen
  #366 = Utf8               MARCH
  #367 = Utf8               cy
  #368 = Utf8               cx
  #369 = Utf8               blue
  #370 = Utf8               cs
  #371 = Utf8               getWidth
  #372 = Utf8               (Ljava/awt/Color;Ljava/awt/Color;F)Ljava/awt/Color;
  #373 = Utf8               (I)V
  #374 = Utf8               ch
  #375 = Utf8               cg
  #376 = Utf8               cf
  #377 = Utf8               ce
  #378 = Utf8               cd
  #379 = Utf8               cc
  #380 = Utf8               cb
  #381 = Utf8               java/lang/System
  #382 = Utf8               ca
  #383 = Utf8               addval
  #384 = Utf8               hiy
  #385 = Utf8               ConstantValue
  #386 = Utf8               (I)C
  #387 = Utf8               by
  #388 = Utf8               Lefloat;
  #389 = Utf8               bx
  #390 = Utf8               bs
  #391 = Utf8               (F)V
  #392 = Utf8               bn
  #393 = Utf8               java/lang/String
  #394 = Utf8               drawRect
  #395 = Utf8               JUNE
  #396 = Utf8               doinits
  #397 = Utf8               Lcal2panel;
  #398 = Utf8               SourceFile
  #399 = Utf8               c2
  #400 = Utf8               charAt
  #401 = Utf8               ay
  #402 = Utf8               java/awt/Component
  #403 = Utf8               dimo
  #404 = Utf8               ax
  #405 = Utf8               as
  #406 = Utf8               IdlePanel
  #407 = Utf8               ai
  #408 = Utf8               bim
  #409 = Utf8               b2
  #410 = Utf8               JULY
  #411 = Utf8               getMonth
  #412 = Utf8               Ljava/util/Date;
  #413 = Utf8               sqrt
  #414 = Utf8               currentTimeMillis
  #415 = Utf8               cos
  #416 = Utf8               (FF)V
  #417 = Utf8               java/awt/Image
  #418 = Utf8               LocalVariables
  #419 = Utf8               col
  #420 = Utf8               npetals
  #421 = Utf8               cols
  #422 = Utf8               colr
  #423 = Utf8               java/util/Date
  #424 = Utf8               (II)Ljava/awt/Image;
  #425 = Utf8               (Ljava/awt/Graphics;FFFFIIFI)V
  #426 = Utf8               Ljava/awt/Color;
  #427 = Utf8               colg
  #428 = Utf8               colb
  #429 = Utf8               ccol
  #430 = Utf8               pink
  #431 = Utf8               MAY
  #432 = Utf8               rotate
  #433 = Utf8               cal2.java
  #434 = Utf8               rim
  #435 = Utf8               [Ljava/awt/Color;
  #436 = Utf8               moveto
  #437 = Utf8               (III)V
  #438 = Utf8               LCtm;
  #439 = Utf8               setColor
  #440 = Utf8               height
  #441 = Utf8               sc
  #442 = Utf8               OCTOBER
  #443 = Utf8               drawdate
  #444 = Utf8               rn
  #445 = Utf8               pop
  #446 = Utf8               blend
  #447 = Utf8               toString
  #448 = Utf8               (Ljava/awt/image/ImageObserver;)I
  #449 = Utf8               stmo
  #450 = Utf8               mvector
  #451 = Utf8               firstdy
  #452 = Utf8               [Ljava/awt/Image;
  #453 = Utf8               bims
  #454 = Utf8               getHeight
  #455 = Utf8               bimh
  #456 = Utf8               r2
  #457 = Utf8               getBlue
  #458 = Utf8               Code
  #459 = Utf8               [I
  #460 = Utf8               (IIII)V
  #461 = Utf8               [F
  #462 = Utf8               maxsc
  #463 = Utf8               (Ljava/awt/Graphics;)V
  #464 = Utf8               (D)D
  #465 = Utf8               armb
  #466 = Utf8               red
  #467 = Utf8               arma
  #468 = Utf8               JANUARY
  #469 = Utf8               translate
  #470 = Utf8               APRIL
  #471 = Utf8               java/awt/Rectangle
  #472 = Utf8               (FFFFFF)V
  #473 = Utf8               nmorphs
  #474 = Utf8               (Ljava/awt/Event;II)Z
  #475 = Utf8               ()V
  #476 = Utf8               DECEMBER
  #477 = Utf8               y
  #478 = Utf8               x
  #479 = Utf8               ()Ljava/awt/Rectangle;
  #480 = Utf8               t
  #481 = Utf8               ()J
  #482 = Utf8               s
  #483 = Utf8               ()I
  #484 = Utf8               r
  #485 = Utf8               ()F
  #486 = Utf8               n
  #487 = Utf8               i
  #488 = Utf8               java/awt/Color
  #489 = Utf8               h
  #490 = Utf8               g
  #491 = Utf8               AUGUST
  #492 = Utf8               f
  #493 = Utf8               e
  #494 = Utf8               d
  #495 = Utf8               c
  #496 = Utf8               b
  #497 = Utf8               Ljava/lang/String;
  #498 = Utf8               a
  #499 = Utf8               morph
  #500 = Utf8               drawImage
  #501 = Utf8               this
  #502 = Utf8               black
  #503 = Utf8               my
  #504 = Utf8               mx
  #505 = Utf8               J
  #506 = Utf8               I
  #507 = Utf8               F
  #508 = Utf8               C
  #509 = Utf8               fillRect
  #510 = Utf8               Ljava/awt/Image;
  #511 = Utf8               length
  #512 = Utf8               loarm
  #513 = Utf8               sin
  #514 = Utf8               sim
  #515 = Utf8               scale
  #516 = Utf8               rimws
  #517 = Utf8               (Ljava/awt/Image;IILjava/awt/image/ImageObserver;)Z
  #518 = Utf8               petal
  #519 = Utf8               ()Ljava/awt/Graphics;
  #520 = Utf8               (Ljava/awt/Color;)V
  #521 = Utf8               getDate
  #522 = Utf8               shisim
```
