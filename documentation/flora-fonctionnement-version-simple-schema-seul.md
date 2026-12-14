```mermaid
%%{init: {"theme": "base", "themeVariables": {"fontFamily": "Arial, sans-serif", "fontSize": "17px", "primaryTextColor": "#172b3a", "lineColor": "#536777"}, "flowchart": {"htmlLabels": true, "curve": "linear", "nodeSpacing": 22, "rankSpacing": 30, "padding": 14}}}%%
flowchart LR
    subgraph DEPART["Démarrage"]
        direction TB
        D1["Préparer les images<br/>et les 8 formes prévues"]
        D2["Partir de la première forme rose"]
        D1 --> D2
    end

    subgraph GESTES["Gestes"]
        direction TB
        G1["Déplacer la souris<br/>Distance au centre = taille de la fleur"]
        G2["Clic souris pour<br/>passer à la forme<br/>et couleur suivantes"]
        G1 ~~~ G2
    end

    subgraph ANIMATION["Boucle d'animation"]
        direction TB
        A1["Tenir compte du temps&nbsp;<br/>et des gestes"]
        A2["Faire tourner la fleur<br/>Adapter sa taille<br/>Changer sa forme<br/>et sa couleur au clic"]
        A3["Composer l’image<br/>fond, logos, date<br/>pétales colorés"]
        A4["Afficher l’image<br/>Répéter la séquence"]
        A1 --> A2 --> A3 --> A4 --> A1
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