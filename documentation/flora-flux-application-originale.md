**Flora — flux logique de l’applet Java originale**

Schéma établi à partir de la décompilation **CFR**, avec recoupement de la
boucle dans Procyon. Il représente le fonctionnement normal de l’applet.
Les flèches pleines indiquent l’exécution ; la flèche pointillée indique les
valeurs que les événements souris modifient pendant que le dessin continue.
Les blocs regroupent les étapes en trois colonnes, dans une disposition
proche du carré.
Le dernier bloc renvoie au bloc 3 : il ferme la boucle principale.

```mermaid
%%{init: {"theme": "base", "themeVariables": {"fontFamily": "Arial, sans-serif", "fontSize": "15px", "primaryTextColor": "#172b3a", "lineColor": "#536777"}, "flowchart": {"htmlLabels": true, "curve": "linear", "nodeSpacing": 22, "rankSpacing": 36, "padding": 12}}}%%
flowchart LR
    subgraph INIT["1 · Initialisation"]
        direction TB
        I1["cal2.init()<br/>Applet de 400 × 400"]
        I2["Charger les 22 GIF<br/>Logos et chiffres ; MediaTracker"]
        I3["Créer cal2panel ; doinits()<br/>8 configurations forme + couleur<br/>Départ : configuration 1, rose"]
        I4["start() lance le fil de dessin<br/>Le constructeur termine<br/>les dimensions des images"]
        I1 --> I2 --> I3 --> I4
    end

    subgraph SOURIS["2 · Souris / AWT"]
        direction TB
        U1["Mouvement, appui,<br/>glisser ou relâchement"]
        U2["IdlePanel.handleEvent()<br/>Mémoriser mx, my et mbutton"]
        U3["Au relâchement : mouseUp()<br/>morph() : indice suivant, modulo 8"]
        U4["mvector() → next()<br/>Nouvelles cibles de forme et couleur<br/>Réarmer les interpolateurs : 2 s"]
        U1 --> U2
        U2 -->|"relâchement seulement"| U3
        U3 --> U4
    end

    subgraph CALCUL["3 · Boucle et calcul"]
        direction TB
        C1["IdlePanel.run()<br/>Tester getGraphics()<br/>Si nul : attendre 5 ms et réessayer"]
        C2["redraw() : préparer le tampon<br/>Fond noir → logos → date courante"]
        C3["Ctm : sauvegarder ; centrer<br/>Échelle selon la distance souris-centre<br/>Plafond : 0,6"]
        C4["petal() : horloge et couleur<br/>Rotation : un tour en 10 s<br/>RVB : val(), interpolation cubique"]
        C1 -->|"contexte disponible"| C2
        C2 --> C3 --> C4
    end

    subgraph RENDU["4 · Rendu"]
        direction TB
        R1["Pétales i = 1 à 13 : push()<br/>Rotation + nuance de couleur<br/>Si i = 1 : val() des 8 paramètres<br/>Interpolation cubique ; durée 2 s"]
        R2["petal2() : construire 4 Béziers<br/>Ctm.curveto() : transformer<br/>les contrôles en coordonnées entières"]
        R3["BCurve() : subdivision récursive<br/>fill() → AWT.fillPolygon()<br/>pop() : restaurer la matrice"]
        R4["Après les 13 pétales<br/>Restaurer la matrice globale<br/>Cadre gris → copie du tampon à l’écran"]
        R1 --> R2 --> R3
        R3 -->|"pétale suivant, jusqu’à 13"| R1
        R3 -->|"après le 13e"| R4
        R4 --> R5["Attendre 5 ms<br/>Reprendre run() — bloc 3"]
    end

    INIT -->|"fil de dessin"| CALCUL
    SOURIS -. "position et cibles" .-> CALCUL
    CALCUL -->|"dessiner les pétales"| RENDU

    classDef init fill:#e7f1ff,stroke:#47729e,color:#172b3a;
    classDef input fill:#fff1dc,stroke:#a67a31,color:#3e321d;
    classDef calc fill:#e7f5ef,stroke:#447b65,color:#173b2d;
    classDef render fill:#f5eafa,stroke:#886599,color:#392344;
    class I1,I2,I3,I4 init;
    class U1,U2,U3,U4 input;
    class C1,C2,C3,C4 calc;
    class R1,R2,R3,R4,R5 render;
    style INIT fill:#f5f9ff,stroke:#9bb6cf
    style SOURIS fill:#fffaf2,stroke:#cfb78e
    style CALCUL fill:#f3faf6,stroke:#9bbfac
    style RENDU fill:#fbf6fd,stroke:#bfa5cb
```

**Précisions de lecture**

L’initialisation et les événements souris alimentent un **fil de dessin
indépendant**. Un clic n’est pas nécessaire pour animer la rotation.
Le relâchement sélectionne la configuration suivante ; déplacer la souris
change l’échelle. `mbutton` est mémorisé, mais le dessin de Flora n’en dépend
pas. La fin d’une interpolation ne déclenche pas de nouveau changement de forme.

Les appels `val()` utilisent une interpolation cubique qui ralentit vers la
cible. Chaque interpolateur démarre son chronomètre à la première lecture
après `next()` et conserve sa cible après 2 000 ms. La couleur est lue avant
la boucle des pétales ; les huit paramètres géométriques sont lus au premier
pétale puis réutilisés pour les douze suivants.

Le schéma suit le cas normal de la fenêtre 400 × 400 : le tampon est créé à
la première image, puis réutilisé. Le code prévoit aussi un dessin direct si
la largeur est au plus 16. La fleur est dessinée **après la date**, qu’elle
peut donc recouvrir. `drawtime` mesure ensuite le temps passé dans `redraw()`.
Les 5 ms d’attente s’ajoutent au travail de dessin et à l’ordonnancement du
système : elles ne garantissent pas une fréquence de 200 images par seconde.

Au démarrage, le premier `addval()` appelle deux fois `mvector()` pour fixer
le départ et la cible à la première configuration. Le constructeur appelle
`start()` **avant** de terminer l’initialisation des dimensions des images :
le schéma conserve cet ordre. L’insertion du panneau dans l’applet a lieu
une fois ce constructeur terminé.

Les branches de gestion exceptionnelles sont laissées hors du dessin pour
sa lisibilité : `hide()` suspend le fil, `show()` le reprend ; une interruption
de l’attente dans `run()` appelle `stop()`. Lors du chargement, une interruption
de l’attente des logos quitte `init()`, alors qu’une interruption de l’attente
des chiffres affiche un message et poursuit l’initialisation. Le `paint()` de
`cal2` est vide : le rendu décrit ici passe par `IdlePanel.run()` et `redraw()`.

**Correspondance avec le code décompilé**

Tous les fichiers du tableau appartiennent à `source/cfr/`.

| Étape du schéma | Fichier et lignes |
| --- | --- |
| Fenêtre, chargement des GIF, attente, création et insertion du panneau | [cal2.java, lignes 18–52](../source/cfr/cal2.java#L18) |
| Répertoire des 8 configurations | [cal2panel.java, lignes 202–212](../source/cfr/cal2panel.java#L202) |
| Interpolateurs et double initialisation de la configuration 1 | [cal2panel.java, lignes 63–111](../source/cfr/cal2panel.java#L63) |
| Ordre du constructeur : configurations, démarrage du fil, dimensions des images | [cal2panel.java, lignes 242–261](../source/cfr/cal2panel.java#L242) |
| Création du fil, attente de 5 ms et boucle `run()` | [IdlePanel.java, lignes 12–23 et 32–47](../source/cfr/IdlePanel.java#L12) |
| Mise à jour des coordonnées souris et du bouton | [IdlePanel.java, lignes 63–80](../source/cfr/IdlePanel.java#L63) |
| Relâchement et passage cyclique à la configuration suivante | [cal2panel.java, lignes 264–268](../source/cfr/cal2panel.java#L264) et [114–120](../source/cfr/cal2panel.java#L114) |
| Préparation du tampon et ordre fond → logos → date | [cal2panel.java, lignes 270–286](../source/cfr/cal2panel.java#L270) |
| Lecture et dessin de la date courante | [cal2panel.java, lignes 214–239](../source/cfr/cal2panel.java#L214) |
| Centrage et échelle pilotée par la souris | [cal2panel.java, lignes 287–298](../source/cfr/cal2panel.java#L287) |
| Rotation temporelle, couleur et boucle de 13 pétales | [cal2panel.java, lignes 144–168](../source/cfr/cal2panel.java#L144) |
| Nuances selon l’indice du pétale | [cal2panel.java, ligne 152 et lignes 171–199](../source/cfr/cal2panel.java#L152) |
| Interpolation des paramètres flottants et entiers, dont RVB | [efloat.java, lignes 16–25 et 39–57](../source/cfr/efloat.java#L16) ; [eint.java, lignes 12–21 et 39–57](../source/cfr/eint.java#L12) |
| Construction du contour par quatre Béziers | [cal2panel.java, lignes 122–133](../source/cfr/cal2panel.java#L122) |
| Transformation des contrôles, subdivision et remplissage AWT | [Ctm.java, lignes 214–223](../source/cfr/Ctm.java#L214), [249–277](../source/cfr/Ctm.java#L249) et [237–241](../source/cfr/Ctm.java#L237) |
| Restauration globale, cadre, copie à l’écran et mesure du temps de dessin | [cal2panel.java, lignes 299–305](../source/cfr/cal2panel.java#L299) |
| Arrêt, suspension et reprise du fil | [IdlePanel.java, lignes 25–29 et 53–61](../source/cfr/IdlePanel.java#L25) |
| Méthode `paint()` vide | [cal2.java, lignes 59–60](../source/cfr/cal2.java#L59) |

La boucle est également vérifiable dans
[source/procyon/IdlePanel.java, lignes 31–43](../source/procyon/IdlePanel.java#L31).
Le diagramme décrit la reconstruction du bytecode original, pas les adaptations
Java de bureau, C++ ou WebAssembly.

Analyse du 5 octobre 2026. Sources repérées au commit
`2a60fd29a85f164dd8c6218dc4c736cb47f9acfb`. Le bloc Mermaid a été rendu et
inspecté avec Mermaid CLI 11.14.0 : rapport largeur/hauteur d’environ 1,09.
Les proportions peuvent varier légèrement selon le lecteur Markdown.
