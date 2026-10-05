**Flora — comprendre son fonctionnement**

Flora affiche une fleur qui tourne en continu. Vous pouvez changer sa taille
avec la souris et passer d’une forme à la suivante en cliquant.

```mermaid
%%{init: {"theme": "base", "themeVariables": {"fontFamily": "Arial, sans-serif", "fontSize": "17px", "primaryTextColor": "#172b3a", "lineColor": "#536777"}, "flowchart": {"htmlLabels": true, "curve": "linear", "nodeSpacing": 22, "rankSpacing": 30, "padding": 14}}}%%
flowchart LR
    subgraph DEPART["Au démarrage"]
        direction TB
        D1["Préparer les images<br/>et les 8 formes prévues"]
        D2["Partir de la première forme,<br/>de couleur rose"]
        D1 --> D2
    end

    subgraph GESTES["Vos gestes"]
        direction TB
        G1["Déplacer la souris<br/>Vers le centre : rétrécir la fleur<br/>Vers l’extérieur : l’agrandir"]
        G2["Relâcher un bouton de souris<br/>Passer à la forme<br/>et à la couleur suivantes"]
        G1 ~~~ G2
    end

    subgraph ANIMATION["L’animation continue"]
        direction TB
        A1["Tenir compte du temps<br/>et de vos gestes"]
        A2["Faire tourner la fleur<br/>Adapter sa taille à la souris<br/>Après un clic : changer doucement<br/>sa forme et sa couleur"]
        A3["Composer l’image<br/>Le fond, les logos et la date<br/>Puis les pétales colorés"]
        A4["Afficher l’image<br/>Puis recommencer en continu,<br/>même sans nouveau geste"]
        A1 --> A2 --> A3 --> A4
    end

    DEPART -->|"lancer l’animation"| ANIMATION
    GESTES -. "agir sur la fleur" .-> ANIMATION

    classDef depart fill:#e7f1ff,stroke:#47729e,color:#172b3a;
    classDef geste fill:#fff1dc,stroke:#a67a31,color:#3e321d;
    classDef animation fill:#e7f5ef,stroke:#447b65,color:#173b2d;
    class D1,D2 depart;
    class G1,G2 geste;
    class A1,A2,A3,A4 animation;
    style DEPART fill:#f5f9ff,stroke:#9bb6cf
    style GESTES fill:#fffaf2,stroke:#cfb78e
    style ANIMATION fill:#f3faf6,stroke:#9bbfac
```

Les deux gestes sont indépendants : vous pouvez déplacer la souris sans cliquer.
La flèche pointillée montre leur influence sur l’animation, qui continue de
tourner même lorsque vous ne faites rien.

Chaque clic, au moment où vous relâchez le bouton, lance un changement progressif
de forme et de couleur sur environ **deux secondes**. Les **huit associations
de forme et de couleur** reviennent toujours dans le même ordre. Sans nouveau
clic, la fleur conserve la forme et la couleur atteintes tout en poursuivant
sa rotation.

Ce schéma présente le fonctionnement général de l’œuvre. La
[version détaillée](flora-flux-application-originale.md) décrit les étapes
internes du programme et donne leurs références précises dans le Java décompilé.

Repères dans le code CFR : [départ et huit formes, cal2panel.java, lignes 77–111 et 202–212](../source/cfr/cal2panel.java#L77) ;
[clic et ordre des formes, lignes 114–120 et 264–268](../source/cfr/cal2panel.java#L114) ;
[rotation et pétales, lignes 144–168](../source/cfr/cal2panel.java#L144) ;
[taille et composition de l’image, lignes 270–305](../source/cfr/cal2panel.java#L270).
